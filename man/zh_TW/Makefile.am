# man pages encoded in Big5
mandir = @mandir@/zh_TW

man_MANS = \
	man8/chpasswd.8 \
	man8/groupadd.8 \
	man8/groupdel.8 \
	man8/groupmod.8 \
	man5/passwd.5 \
	man8/useradd.8 \
	man8/userdel.8 \
	man8/usermod.8

if WITH_CHFN
man_MANS += man1/chfn.1
endif

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_NEWGRP
man_MANS += man1/newgrp.1
endif

if WITH_SU
man_MANS += man1/su.1
endif

EXTRA_DIST = $(man_MANS)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chfn.1 \
	man1/chsh.1 \
	man1/newgrp.1 \
	man1/su.1
