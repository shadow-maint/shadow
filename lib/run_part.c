#include "config.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <lib/prototypes.h>

#include "io/fprintf.h"
#include "run_part.h"
#include "shadowlog.h"
#include "string/sprintf/aprintf.h"


static int run_part(char *script_path, const char *name, const char *action)
{
	pid_t pid;
	int wait_status;
	pid_t pid_status;
	char *args[] = { script_path, NULL };

	pid=fork();
	if (pid==-1) {
		fprinte(log_get_logfd(), "fork");
		return 1;
	}
	if (pid==0) {
		setenv("ACTION",action,1);
		setenv("SUBJECT",name,1);
		execv(script_path,args);
		fprinte(log_get_logfd(), "execv");
		_exit(1);
	}

	pid_status = wait(&wait_status);
	if (pid_status == pid) {
		return (wait_status);
	}

	fprinte(log_get_logfd(), "wait");
	return (1);
}

int run_parts(const char *directory, const char *name, const char *action)
{
	struct dirent **namelist;
	int scanlist;
	int execute_result = 0;

	scanlist = scandir(directory, &namelist, NULL, alphasort);
	if (scanlist<=0) {
		return (0);
	}

	for (int i = 0; i < scanlist; i++) {
		char         *s;
		struct stat  sb;

		s = aprintf("%s/%s", directory, namelist[i]->d_name);
		if (s == NULL) {
			fprinte(log_get_logfd(), "aprintf");
			for (; i < scanlist; i++) {
				free(namelist[i]);
			}
			free(namelist);
			return (1);
		}

		execute_result = 0;
		if (stat(s, &sb) == -1) {
			fprinte(log_get_logfd(), "stat");
			free(s);
			for (; i < scanlist; i++) {
				free(namelist[i]);
			}
			free(namelist);
			return (1);
		}

		if (S_ISREG(sb.st_mode) || S_ISLNK(sb.st_mode)) {
			execute_result = run_part(s, name, action);
		}

		free(s);

		if (execute_result!=0) {
			fprintf(log_get_logfd(),
				"%s: did not exit cleanly.\n",
			    namelist[i]->d_name);
			for (; i < scanlist; i++) {
				free(namelist[i]);
			}
			break;
		}

		free(namelist[i]);
	}
	free(namelist);

	return (execute_result);
}

