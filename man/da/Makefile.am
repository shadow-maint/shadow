
mandir = @mandir@/da

# 2012.01.28 - activate manpages with more than 50% translated messages
man_MANS = \
	man8/groupdel.8 \
	man5/gshadow.5

if WITH_CHFN
man_MANS += man1/chfn.1
endif

if WITH_NEWGRP
man_MANS += man1/newgrp.1 man1/sg.1
endif

if WITH_NOLOGIN
man_MANS += man8/nologin.8
endif

if WITH_VIPW
man_MANS += man8/vigr.8 man8/vipw.8
endif

man_nopam = 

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
	man1/chfn.1 \
	man1/newgrp.1 \
	man1/sg.1 \
	man8/nologin.8 \
	man8/vigr.8 \
	man8/vipw.8
