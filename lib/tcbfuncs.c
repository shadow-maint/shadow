/*
 * SPDX-FileCopyrightText: 2001 Rafal Wojtczuk, Solar Designer
 * SPDX-License-Identifier: 0BSD
 */

#define _GNU_SOURCE

#include "config.h"

#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tcb.h>
#include <unistd.h>

#include "defines.h"
#include "fs/readlink/readlinknul.h"
#include "getdef.h"
#include "io/fprintf.h"
#include "macro/defer.h"
#include "prototypes.h"
#include "tcbfuncs.h"
#include "shadowio.h"
#include "shadowlog.h"
#include "string/sprintf/aprintf.h"
#include "string/strcmp/streq.h"
#include "string/strcmp/strprefix.h"


#define SHADOWTCB_HASH_BY 1000
#define SHADOWTCB_LOCK_SUFFIX ".lock"

static /*@null@*//*@only@*/char *stored_tcb_user = NULL;

shadowtcb_status shadowtcb_drop_priv (void)
{
	if (!getdef_bool ("USE_TCB")) {
		return SHADOWTCB_SUCCESS;
	}

	if (NULL != stored_tcb_user) {
		if (tcb_drop_priv (stored_tcb_user) == 0) {
			return SHADOWTCB_SUCCESS;
		}
	}

	return SHADOWTCB_FAILURE;
}

shadowtcb_status shadowtcb_gain_priv (void)
{
	if (!getdef_bool ("USE_TCB")) {
		return SHADOWTCB_SUCCESS;
	}

	return (tcb_gain_priv () == 0) ? SHADOWTCB_SUCCESS : SHADOWTCB_FAILURE;
}

/* In case something goes wrong, we return immediately, not polluting the
 * code with free(). All errors are fatal, so the application is expected
 * to exit soon.
 */
#define OUT_OF_MEMORY do { \
	fprintf (log_get_logfd(), _("%s: out of memory\n"), log_get_progname()); \
	(void) fflush (log_get_logfd()); \
} while (false)

/* Returns user's tcb directory path relative to TCB_DIR. */
static /*@null@*/ char *shadowtcb_path_rel (const char *name, uid_t uid)
{
	char *ret;

	if (!getdef_bool ("TCB_SYMLINKS") || uid < SHADOWTCB_HASH_BY) {
		ret = strdup(name);
	} else if (uid < SHADOWTCB_HASH_BY * SHADOWTCB_HASH_BY) {
		ret = aprintf(":%dK/%s", uid / SHADOWTCB_HASH_BY, name);
	} else {
		ret = aprintf(":%dM/:%dK/%s",
		              uid / (SHADOWTCB_HASH_BY * SHADOWTCB_HASH_BY),
		              (uid % (SHADOWTCB_HASH_BY * SHADOWTCB_HASH_BY)) / SHADOWTCB_HASH_BY,
		              name);
	}
	if (ret == NULL) {
		OUT_OF_MEMORY;
		return NULL;
	}
	return ret;
}

static /*@null@*/ char *shadowtcb_path_rel_existing (const char *name)
{
	char *path, *rval;
	struct stat st;
	char link[8192];

	path = aprintf(TCB_DIR "/%s", name);
	if (path == NULL) {
		OUT_OF_MEMORY;
		return NULL;
	}
	if (lstat (path, &st) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot stat %s"), log_get_progname(), path);
		free (path);
		return NULL;
	}
	if (S_ISDIR (st.st_mode)) {
		free (path);
		rval = strdup (name);
		if (NULL == rval) {
			OUT_OF_MEMORY;
			return NULL;
		}
		return rval;
	}
	if (!S_ISLNK (st.st_mode)) {
		fprintf (log_get_logfd(),
		         _("%s: %s is neither a directory, nor a symlink.\n"),
		         log_get_progname(), path);
		free (path);
		return NULL;
	}
	if (readlinknul_a(path, link) == -1) {
		fprinte(log_get_logfd(), _("%s: Cannot read symbolic link %s"),
		        log_get_progname(), path);
		free (path);
		return NULL;
	}
	free (path);
	rval = strdup (link);
	if (NULL == rval) {
		OUT_OF_MEMORY;
		return NULL;
	}
	return rval;
}

static /*@null@*/ char *shadowtcb_path (const char *name, uid_t uid)
{
	char *ret, *rel;

	rel = shadowtcb_path_rel (name, uid);
	if (NULL == rel) {
		return NULL;
	}
	ret = aprintf(TCB_DIR "/%s", rel);
	if (ret == NULL) {
		OUT_OF_MEMORY;
		free (rel);
		return NULL;
	}
	free (rel);
	return ret;
}

static /*@null@*/ char *shadowtcb_path_existing (const char *name)
{
	char *ret, *rel;

	rel = shadowtcb_path_rel_existing (name);
	if (NULL == rel) {
		return NULL;
	}
	ret = aprintf(TCB_DIR "/%s", rel);
	if (ret == NULL) {
		OUT_OF_MEMORY;
		free (rel);
		return NULL;
	}
	free (rel);
	return ret;
}

static shadowtcb_status mkdir_leading (const char *name, uid_t uid)
{
	char         *ind, *dir, *ptr, *path;
	struct stat  st;

	path = shadowtcb_path_rel(name, uid);
	defer {free(path);}
	if (NULL == path) {
		return SHADOWTCB_FAILURE;
	}
	ptr = path;
	if (stat (TCB_DIR, &st) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot stat %s"),
		        log_get_progname(), TCB_DIR);
		return SHADOWTCB_FAILURE;
	}
	while (NULL != (ind = strchr(ptr, '/'))) {
		stpcpy(ind, "");
		dir = aprintf(TCB_DIR "/%s", path);
		defer {free(dir);}
		if (dir == NULL) {
			OUT_OF_MEMORY;
			return SHADOWTCB_FAILURE;
		}
		if ((mkdir (dir, 0700) != 0) && (errno != EEXIST)) {
			fprinte(log_get_logfd(), _("%s: Cannot create directory %s"),
			        log_get_progname(), dir);
			return SHADOWTCB_FAILURE;
		}
		if (chown (dir, 0, st.st_gid) != 0) {
			fprinte(log_get_logfd(), _("%s: Cannot change owner of %s"),
			        log_get_progname(), dir);
			return SHADOWTCB_FAILURE;
		}
		if (chmod (dir, 0711) != 0) {
			fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
			        log_get_progname(), dir);
			return SHADOWTCB_FAILURE;
		}
		*ind = '/';
		ptr = ind + 1;
	}
	return SHADOWTCB_SUCCESS;
}

static shadowtcb_status unlink_suffs (const char *user)
{
	static char *suffs[] = { "+", "-", SHADOWTCB_LOCK_SUFFIX };
	char *tmp;
	int i;

	for (i = 0; i < 3; i++) {
		tmp = aprintf(TCB_FMT "%s", user, suffs[i]);
		if (tmp == NULL) {
			OUT_OF_MEMORY;
			return SHADOWTCB_FAILURE;
		}
		if ((unlink (tmp) != 0) && (errno != ENOENT)) {
			fprinte(log_get_logfd(), "%s: unlink: %s", log_get_progname(), tmp);
			free (tmp);
			return SHADOWTCB_FAILURE;
		}
		free (tmp);
	}

	return SHADOWTCB_SUCCESS;
}

/* path should be a relative existing tcb directory */
static shadowtcb_status
rmdir_leading(const char *relpath)
{
	char  *ind, *path, *p;

	path = aprintf(TCB_DIR "/%s", relpath);
	defer {free(path);}
	if (path == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}

	p = strprefix(path, TCB_DIR "/");

	while ((ind = strrchr(p, '/'))) {
		stpcpy(ind, "");

		if (rmdir(path) != 0) {
			if (errno != ENOTEMPTY) {
				fprinte(log_get_logfd(),
				        _("%s: Cannot remove directory %s"),
				        log_get_progname(), path);
				return SHADOWTCB_FAILURE;
			}
			break;
		}
	}
	return SHADOWTCB_SUCCESS;
}

static shadowtcb_status move_dir (const char *user_newname, uid_t user_newid)
{
	char         *olddir, *newdir;
	char         *real_old_dir, *real_new_dir;
	char         *real_old_dir_rel, *real_new_dir_rel;
	uid_t        old_uid, the_newid;
	struct stat  oldmode;

	if (NULL == stored_tcb_user)
		return SHADOWTCB_FAILURE;

	olddir = aprintf(TCB_DIR "/%s", stored_tcb_user);
	defer {free(olddir);}
	if (olddir == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	if (stat (olddir, &oldmode) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot stat %s"),
		        log_get_progname(), olddir);
		return SHADOWTCB_FAILURE;
	}
	old_uid = oldmode.st_uid;
	the_newid = (user_newid == -1) ? old_uid : user_newid;

	real_old_dir = shadowtcb_path_existing(stored_tcb_user);
	defer {free(real_old_dir);}
	if (NULL == real_old_dir)
		return SHADOWTCB_FAILURE;

	real_new_dir = shadowtcb_path (user_newname, the_newid);
	defer {free(real_new_dir);}
	if (NULL == real_new_dir)
		return SHADOWTCB_FAILURE;

	if (streq(real_old_dir, real_new_dir))
		return SHADOWTCB_SUCCESS;

	real_old_dir_rel = shadowtcb_path_rel_existing (stored_tcb_user);
	defer {free(real_old_dir_rel);}
	if (NULL == real_old_dir_rel)
		return SHADOWTCB_FAILURE;

	if (mkdir_leading(user_newname, the_newid) == SHADOWTCB_FAILURE)
		return SHADOWTCB_FAILURE;

	if (rename (real_old_dir, real_new_dir) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot rename %s to %s"),
		        log_get_progname(), real_old_dir, real_new_dir);
		return SHADOWTCB_FAILURE;
	}
	if (rmdir_leading(real_old_dir_rel) == SHADOWTCB_FAILURE)
		return SHADOWTCB_FAILURE;

	if ((unlink (olddir) != 0) && (errno != ENOENT)) {
		fprinte(log_get_logfd(), _("%s: Cannot remove %s"),
		        log_get_progname(), olddir);
		return SHADOWTCB_FAILURE;
	}
	newdir = aprintf(TCB_DIR "/%s", user_newname);
	defer {free(newdir);}
	if (newdir == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	real_new_dir_rel = shadowtcb_path_rel (user_newname, the_newid);
	defer {free(real_new_dir_rel);}
	if (NULL == real_new_dir_rel)
		return SHADOWTCB_FAILURE;

	if (   !streq(real_new_dir, newdir)
	    && (symlink (real_new_dir_rel, newdir) != 0)) {
		fprinte(log_get_logfd(), _("%s: Cannot create symbolic link %s"),
		        log_get_progname(), real_new_dir_rel);
		return SHADOWTCB_FAILURE;
	}
	return SHADOWTCB_SUCCESS;
}

shadowtcb_status shadowtcb_set_user (const char* name)
{
	char *buf;
	shadowtcb_status retval;

	if (!getdef_bool ("USE_TCB")) {
		return SHADOWTCB_SUCCESS;
	}

	free (stored_tcb_user);

	stored_tcb_user = strdup (name);
	if (NULL == stored_tcb_user) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	buf = aprintf(TCB_FMT, name);
	if (buf == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}

	retval = (spw_setdbname (buf) != 0) ? SHADOWTCB_SUCCESS : SHADOWTCB_FAILURE;
	free (buf);
	return retval;
}

/* tcb directory must be empty before shadowtcb_remove is called. */
shadowtcb_status shadowtcb_remove (const char *name)
{
	shadowtcb_status ret = SHADOWTCB_SUCCESS;
	char *path = shadowtcb_path_existing (name);
	char *rel = shadowtcb_path_rel_existing (name);
	if (NULL == path) {
		free(rel);
		return SHADOWTCB_FAILURE;
	}
	if (NULL == rel) {
		free(path);
		return SHADOWTCB_FAILURE;
	}
	if (rmdir (path) != 0) {
		free(path);
		free(rel);
		return SHADOWTCB_FAILURE;
	}
	free(path);
	if (rmdir_leading (rel) == SHADOWTCB_FAILURE) {
		free(rel);
		return SHADOWTCB_FAILURE;
	}
	free(rel);
	path = aprintf(TCB_DIR "/%s", name);
	if (path == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	if ((unlink (path) != 0) && (errno != ENOENT)) {
		ret = SHADOWTCB_FAILURE;
	}
	free (path);
	return ret;
}

shadowtcb_status shadowtcb_move (/*@NULL@*/const char *user_newname, uid_t user_newid)
{
	char         *tcbdir, *shadow;
	struct stat  dirmode, filemode;

	if (!getdef_bool ("USE_TCB")) {
		return SHADOWTCB_SUCCESS;
	}
	if (NULL == stored_tcb_user) {
		return SHADOWTCB_FAILURE;
	}
	if (NULL == user_newname) {
		user_newname = stored_tcb_user;
	}
	if (move_dir (user_newname, user_newid) == SHADOWTCB_FAILURE) {
		return SHADOWTCB_FAILURE;
	}
	if (-1 == user_newid) {
		return SHADOWTCB_SUCCESS;
	}
	tcbdir = aprintf(TCB_DIR "/%s", user_newname);
	defer {free(tcbdir);}
	if (tcbdir == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	shadow = aprintf(TCB_FMT, user_newname);
	defer {free(shadow);}
	if (shadow == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	if (stat (tcbdir, &dirmode) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot stat %s"),
		        log_get_progname(), tcbdir);
		return SHADOWTCB_FAILURE;
	}
	if (chown (tcbdir, 0, 0) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change owners of %s"),
		        log_get_progname(), tcbdir);
		return SHADOWTCB_FAILURE;
	}
	if (chmod (tcbdir, 0700) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
		        log_get_progname(), tcbdir);
		return SHADOWTCB_FAILURE;
	}
	if (lstat (shadow, &filemode) != 0) {
		if (errno != ENOENT) {
			fprinte(log_get_logfd(), _("%s: Cannot lstat %s"),
			        log_get_progname(), shadow);
			return SHADOWTCB_FAILURE;
		}
		fprintf (log_get_logfd(),
		         _("%s: Warning, user %s has no tcb shadow file.\n"),
		         log_get_progname(), user_newname);
	} else {
		if (!S_ISREG (filemode.st_mode) ||
			filemode.st_nlink != 1) {
			fprintf (log_get_logfd(),
			         _("%s: Emergency: %s's tcb shadow is not a "
			           "regular file with st_nlink=1.\n"
			           "The account is left locked.\n"),
			         log_get_progname(), user_newname);
			return SHADOWTCB_FAILURE;
		}
		if (chown (shadow, user_newid, filemode.st_gid) != 0) {
			fprinte(log_get_logfd(), _("%s: Cannot change owner of %s"),
			        log_get_progname(), shadow);
			return SHADOWTCB_FAILURE;
		}
		if (chmod (shadow, filemode.st_mode & 07777) != 0) {
			fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
			        log_get_progname(), shadow);
			return SHADOWTCB_FAILURE;
		}
	}
	if (unlink_suffs(user_newname) == SHADOWTCB_FAILURE)
		return SHADOWTCB_FAILURE;

	if (chown (tcbdir, user_newid, dirmode.st_gid) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change owner of %s"),
		        log_get_progname(), tcbdir);
		return SHADOWTCB_FAILURE;
	}
	if (chmod (tcbdir, dirmode.st_mode & 07777) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
		        log_get_progname(), tcbdir);
		return SHADOWTCB_FAILURE;
	}
	return SHADOWTCB_SUCCESS;
}

shadowtcb_status shadowtcb_create (const char *name, uid_t uid)
{
	int           fd;
	char          *dir, *shadow;
	gid_t         shadowgid, authgid;
	struct stat   tcbdir_stat;
	struct group  *gr;

	if (!getdef_bool ("USE_TCB")) {
		return SHADOWTCB_SUCCESS;
	}
	if (stat (TCB_DIR, &tcbdir_stat) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot stat %s"),
		        log_get_progname(), TCB_DIR);
		return SHADOWTCB_FAILURE;
	}
	shadowgid = tcbdir_stat.st_gid;
	authgid = shadowgid;
	if (getdef_bool ("TCB_AUTH_GROUP")) {
		gr = getgrnam ("auth");
		if (NULL != gr) {
			authgid = gr->gr_gid;
		}
	}

	dir = aprintf(TCB_DIR "/%s", name);
	defer {free(dir);}
	if (dir == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	shadow = aprintf(TCB_FMT, name);
	defer {free(shadow);}
	if (shadow == NULL) {
		OUT_OF_MEMORY;
		return SHADOWTCB_FAILURE;
	}
	if (mkdir (dir, 0700) != 0) {
		fprinte(log_get_logfd(), "%s: mkdir: %s", log_get_progname(), dir);
		return SHADOWTCB_FAILURE;
	}
	fd = open (shadow, O_RDWR | O_CREAT | O_TRUNC, 0600);
	if (fd < 0) {
		fprinte(log_get_logfd(), _("%s: Cannot open %s"),
		        log_get_progname(), shadow);
		return SHADOWTCB_FAILURE;
	}
	defer {close(fd);}
	if (fchown (fd, 0, authgid) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change owner of %s"),
		        log_get_progname(), shadow);
		return SHADOWTCB_FAILURE;
	}
	if (fchmod (fd, (mode_t) ((authgid == shadowgid) ? 0600 : 0640)) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
		        log_get_progname(), shadow);
		return SHADOWTCB_FAILURE;
	}
	if (chown (dir, 0, authgid) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change owner of %s"),
		        log_get_progname(), dir);
		return SHADOWTCB_FAILURE;
	}
	if (chmod (dir, (mode_t) ((authgid == shadowgid) ? 02700 : 02710)) != 0) {
		fprinte(log_get_logfd(), _("%s: Cannot change mode of %s"),
		        log_get_progname(), dir);
		return SHADOWTCB_FAILURE;
	}
	if (   (shadowtcb_set_user (name) == SHADOWTCB_FAILURE)
	    || (shadowtcb_move (NULL, uid) == SHADOWTCB_FAILURE))
	{
		return SHADOWTCB_FAILURE;
	}
	return SHADOWTCB_SUCCESS;
}

