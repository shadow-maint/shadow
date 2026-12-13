/* SPDX-License-Identifier: BSD-3-Clause */


#include <stdio.h>
#include <unistd.h>

#include "atoi/a2i.h"
#include "io/fprintf.h"
#include "subid.h"
#include "stdlib.h"


/* Test program for the subid freeing routine */

static const char Prog[] = "free_subid_range";

static void usage(void)
{
	eprintf("Usage: %s [-g] user start count\n", Prog);
	eprintf("    Release a user's subuid (or with -g, subgid) range\n");
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[])
{
	int c;
	bool ok;
	struct subordinate_range range;
	bool group = false;   // get subuids by default

	if (!subid_init(Prog, stderr))
		eprinte("subid_init");
	while ((c = getopt(argc, argv, "g")) != EOF) {
		switch(c) {
		case 'g': group = true; break;
		default: usage();
		}
	}
	argv = &argv[optind];
	argc = argc - optind;
	if (argc < 3)
		usage();
	range.owner = argv[0];
	a2i(unsigned long, &range.start, argv[1], NULL, 0, default, default);
	a2i(unsigned long, &range.count, argv[2], NULL, 0, default, default);
	if (group)
		ok = subid_ungrant_gid_range(&range);
	else
		ok = subid_ungrant_uid_range(&range);

	if (!ok) {
		eprintf("Failed freeing id range\n");
		exit(EXIT_FAILURE);
	}

	return 0;
}
