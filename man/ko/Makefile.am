
mandir = @mandir@/ko

man_MANS = \
	man5/passwd.5

if WITH_CHFN
man_MANS += man1/chfn.1
endif

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_LOGIN
man_MANS += man1/login.1
endif

if WITH_SU
man_MANS += man1/su.1
endif

if WITH_VIPW
man_MANS += man8/vigr.8 man8/vipw.8
endif
# newgrp.1 must be updated
#	newgrp.1

EXTRA_DIST = $(man_MANS)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chfn.1 \
	man1/chsh.1 \
	man1/login.1 \
	man1/su.1 \
	man8/vigr.8 \
	man8/vipw.8
