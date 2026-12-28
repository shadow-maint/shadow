mandir = @mandir@/sv

# 2012.01.28 - activate manpages with more than 50% translated messages
man_MANS = \
	man1/chage.1 \
	man3/getspnam.3 \
	man8/groupadd.8 \
	man8/groupdel.8 \
	man8/groupmod.8 \
	man8/grpck.8 \
	man5/gshadow.5 \
	man1/passwd.1 \
	man5/passwd.5 \
	man8/pwck.8 \
	man3/shadow.3 \
	man8/userdel.8

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_FAILLOG
man_MANS += man5/faillog.5 man8/faillog.8
endif

if WITH_NEWGRP
man_MANS += man1/newgrp.1 man1/sg.1
endif

if WITH_NOLOGIN
man_MANS += man8/nologin.8
endif

if WITH_SU
man_MANS += man5/suauth.5
endif

if WITH_VIPW
man_MANS += man8/vigr.8 man8/vipw.8
endif

if ENABLE_LASTLOG
man_MANS += man8/lastlog.8
endif

man_nopam =

if WITH_LOGIN_OR_SU
man_nopam += man5/limits.5 man5/porttime.5
endif

if !USE_PAM
man_MANS += $(man_nopam)
endif

EXTRA_DIST = \
	$(man_MANS)

if USE_PAM
EXTRA_DIST += $(man_nopam)
endif

include ../generate_translations.mak

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chsh.1 \
	man1/newgrp.1 \
	man1/sg.1 \
	man5/faillog.5 \
	man5/limits.5 \
	man5/porttime.5 \
	man5/suauth.5 \
	man8/faillog.8 \
	man8/nologin.8 \
	man8/vigr.8 \
	man8/vipw.8
