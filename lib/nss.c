#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdatomic.h>

#include "alloc/malloc.h"
#include "io/fprintf.h"
#include "prototypes.h"
#include "../libsubid/subid.h"
#include "shadowlog.h"
#include "string/ctype/isascii.h"
#include "string/sprintf/stprintf.h"
#include "string/strcmp/strcaseprefix.h"
#include "string/strcmp/streq.h"
#include "string/strcmp/strprefix.h"
#include "string/strspn/stpspn.h"
#include "string/strtok/stpsep.h"


#define NSSWITCH "/etc/nsswitch.conf"

// NSS plugin handling for subids
// If nsswitch has a line like
//    subid: sssd
// then sssd will be consulted for subids.  Unlike normal NSS dbs,
// only one db is supported at a time.  That's open to debate, but
// the subids are a pretty limited resource, and local files seem
// bound to step on any other allocations leading to insecure
// conditions.
static atomic_flag nss_init_started;
static atomic_bool nss_init_completed;

static struct subid_nss_ops *subid_nss;

bool nss_is_initialized() {
	return atomic_load(&nss_init_completed);
}

static void nss_exit(void) {
	if (nss_is_initialized() && subid_nss) {
		dlclose(subid_nss->handle);
		free(subid_nss);
		subid_nss = NULL;
	}
}

// nsswitch_path is an argument only to support testing.
void
nss_init(const char *nsswitch_path) {
	char    *line, *p;
	char    libname[64];
	FILE    *nssfp = NULL;
	void    *h;
	size_t  len;

	if (atomic_flag_test_and_set(&nss_init_started)) {
		// Another thread has started nss_init, wait for it to complete
		while (!atomic_load(&nss_init_completed))
			usleep(100);
		return;
	}

	if (!nsswitch_path)
		nsswitch_path = NSSWITCH;

	// read nsswitch.conf to check for a line like:
	//   subid:	files
	nssfp = fopen(nsswitch_path, "r");
	if (!nssfp) {
		if (errno != ENOENT)
			fprinte(log_get_logfd(), "Failed opening %s", nsswitch_path);

		atomic_store(&nss_init_completed, true);
		return;
	}

	p = NULL;
	line = malloc_T(0, char);
	len = 0;
	while (getline(&line, &len, nssfp) != -1) {
		if (stpsep(line, "\n") == NULL) {
			fprintf(log_get_logfd(), "%s: Non-text file.\n", nsswitch_path);
			goto null_subid;
		}
		if (strprefix(line, "#"))
			continue;
		if (strlen(line) < 7)
			continue;
		if (!strcaseprefix(line, "subid:"))
			continue;
		p = &line[6];
		p = stpspn(p, CTYPE_BLANK_C);
		if (!streq(p, ""))
			break;
		p = NULL;
	}
	if (p == NULL) {
		goto null_subid;
	}
	stpsep(p, CTYPE_BLANK_C);
	if (streq(p, "")) {
		fprintf(log_get_logfd(), "No usable subid NSS module found, using files\n");
		// subid_nss has to be null here, but to ease reviews:
		goto null_subid;
	}
	if (streq(p, "files")) {
		goto null_subid;
	}
	if (strlen(p) > 50) {
		fprintf(log_get_logfd(), "Subid NSS module name too long (longer than 50 characters): %s\n", p);
		fprintf(log_get_logfd(), "Using files\n");
		goto null_subid;
	}
	stprintf_a(libname, "libsubid_%s.so", p);
	h = dlopen(libname, RTLD_LAZY);
	if (!h) {
		fprintf(log_get_logfd(), "Error opening %s: %s\n", libname, dlerror());
		fprintf(log_get_logfd(), "Using files\n");
		goto null_subid;
	}
	subid_nss = malloc_T(1, struct subid_nss_ops);
	if (!subid_nss) {
		goto close_lib;
	}
	subid_nss->has_range = dlsym(h, "shadow_subid_has_range");
	if (!subid_nss->has_range) {
		fprintf(log_get_logfd(), "%s did not provide @has_range@\n", libname);
		goto close_lib;
	}
	subid_nss->list_owner_ranges = dlsym(h, "shadow_subid_list_owner_ranges");
	if (!subid_nss->list_owner_ranges) {
		fprintf(log_get_logfd(), "%s did not provide @list_owner_ranges@\n", libname);
		goto close_lib;
	}
	subid_nss->find_subid_owners = dlsym(h, "shadow_subid_find_subid_owners");
	if (!subid_nss->find_subid_owners) {
		fprintf(log_get_logfd(), "%s did not provide @find_subid_owners@\n", libname);
		goto close_lib;
	}
	subid_nss->free = dlsym(h, "shadow_subid_free");
	if (!subid_nss->free) {
		fprintf(log_get_logfd(), "%s did not provide @subid_free@\n", libname);
		goto close_lib;
	}
	subid_nss->handle = h;
	goto done;

close_lib:
	dlclose(h);
	free(subid_nss);
null_subid:
	subid_nss = NULL;

done:
	atomic_store(&nss_init_completed, true);
	free(line);
	if (nssfp) {
		atexit(nss_exit);
		fclose(nssfp);
	}
}

struct subid_nss_ops *get_subid_nss_handle() {
	nss_init(NULL);
	return subid_nss;
}
