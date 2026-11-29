/*
 * SPDX-FileCopyrightText:  2023, Iker Pedrosa <ipedrosa@redhat.com>
 *
 * SPDX-License-Identifier:  BSD-3-Clause
 */

#include "config.h"

#include <systemd/sd-login.h>

#include "attr.h"
#include "defines.h"
#include "macro/defer.h"
#include "prototypes.h"


int get_session_host (char **out, pid_t main_pid)
{
	char *host = NULL;
	char *session = NULL;
	int ret;

	ret = sd_pid_get_session(main_pid, &session);
	if (ret < 0) {
		return ret;
	}
	defer {free(session);}
	ret = sd_session_get_remote_host (session, &host);
	if (ret < 0)
		return ret;

	*out = host;
	return ret;
}

unsigned long active_sessions_count(const char *name, unsigned long)
{
	struct passwd *pw;
	unsigned long count = 0;

	pw = prefix_getpwnam(name);
	if (pw == NULL) {
		return 0;
	}

	count = sd_uid_get_sessions(pw->pw_uid, 0, NULL);

	return count;
}
