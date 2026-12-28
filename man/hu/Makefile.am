
mandir = @mandir@/hu

man_MANS = \
	man1/gpasswd.1 \
	man1/passwd.1 \
	man5/passwd.5

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_LOGIN
man_MANS += man1/login.1
endif

if WITH_NEWGRP
man_MANS += man1/newgrp.1 man1/sg.1
endif

if WITH_SU
man_MANS += man1/su.1
endif

if ENABLE_LASTLOG
man_MANS += man8/lastlog.8
endif

EXTRA_DIST = $(man_MANS)
 

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chsh.1 \
	man1/login.1 \
	man1/newgrp.1 \
	man1/sg.1 \
	man1/su.1
