
mandir = @mandir@/fi

man_MANS =

if WITH_CHFN
man_MANS += man1/chfn.1
endif

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_SU
man_MANS += man1/su.1
endif

# Outdated manpages
#	passwd.1 (https://bugs.launchpad.net/ubuntu/+bug/384024)

EXTRA_DIST = $(man_MANS)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chfn.1 \
	man1/chsh.1 \
	man1/su.1
