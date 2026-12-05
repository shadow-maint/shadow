#include "config.h"

#include "btrfs.h"

#include <errno.h>
#include <fcntl.h>

#include <linux/btrfs_tree.h>
#include <linux/magic.h>
#include <sys/statfs.h>
#include <stdbool.h>

#include "prototypes.h"

#ifdef WITH_SELINUX
#  include <selinux/selinux.h>
#endif


#define PATH_ENV  "/usr/bin/env"


static int run_btrfs_subvolume_cmd(const char *subcmd, const char *arg1, const char *arg2)
{
	int status = 0;
	const char *cmd = PATH_ENV;
	const char *argv[] = {
		"env",
		"btrfs",
		"subvolume",
		subcmd,
		arg1,
		arg2,
		NULL
	};

	if (access(cmd, X_OK) == -1)
		return 1;

	if (run_command(cmd, argv, NULL, &status))
		return -1;

	return status;
}


int btrfs_create_subvolume(const char *path)
{
#ifdef WITH_SELINUX
	if (is_selinux_enabled()) {
		int saved_errno = 0;
		int path_descriptor = -1;
		char *fscreatecon = NULL;

		int command_status = getfscreatecon_raw(&fscreatecon);
		if (command_status != 0)
			return command_status;

		command_status = run_btrfs_subvolume_cmd("create", path, NULL);
		/*
		 * If the context is NULL, no explicit creation context
		 * is selected, so we don't need to relabel.
		 */
		if (command_status != 0 || fscreatecon == NULL) {
			saved_errno = errno;
			freecon(fscreatecon);
			errno = saved_errno;
			return command_status;
		}

		command_status = open(path,
			O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (command_status == -1) {
			saved_errno = errno;
			freecon(fscreatecon);
			errno = saved_errno;
			return command_status;
		}
		path_descriptor = command_status;

		command_status = fsetfilecon_raw(path_descriptor, fscreatecon);

		saved_errno = errno;
		freecon(fscreatecon);
		close(path_descriptor);
		errno = saved_errno;
		return command_status;
	}
#endif
	return run_btrfs_subvolume_cmd("create", path, NULL);
}


int btrfs_remove_subvolume(const char *path)
{
	return run_btrfs_subvolume_cmd("delete", "-C", path);
}


/* Adapted from btrfsprogs */
/*
 * This intentionally duplicates btrfs_util_is_subvolume_fd() instead of opening
 * a file descriptor and calling it, because fstat() and fstatfs() don't accept
 * file descriptors opened with O_PATH on old kernels (before v3.6 and before
 * v3.12, respectively), but stat() and statfs() can be called on a path that
 * the user doesn't have read or write permissions to.
 *
 * returns:
 *   1 - btrfs subvolume
 *   0 - not btrfs subvolume
 *  -1 - error
 */
int btrfs_is_subvolume(const char *path)
{
	struct stat    st;
	struct statfs  sfs;

	if (statfs(path, &sfs) == -1)
		return -1;
	if (!is_btrfs(&sfs))
		return 0;

	if (stat(path, &st) == -1)
		return -1;

	if (st.st_ino != BTRFS_FIRST_FREE_OBJECTID || !S_ISDIR(st.st_mode)) {
		return 0;
	}

	return 1;
}


bool
is_btrfs(const struct statfs *sfs)
{
	return sfs->f_type == BTRFS_SUPER_MAGIC;
}
