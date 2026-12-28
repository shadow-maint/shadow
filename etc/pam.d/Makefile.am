# This is a dummy Makefile.am to get automake work flawlessly,
# and also cooperate to make a distribution for `make dist'

pamd_files = \
	chpasswd \
	newusers \
	passwd

if WITH_CHFN
pamd_files += chfn
endif
if WITH_CHSH
pamd_files += chsh
endif
if WITH_LOGIN
pamd_files += login
endif
if WITH_SU
pamd_files += su
endif

if USE_PAM
pamddir = $(sysconfdir)/pam.d
pamd_DATA = $(pamd_files)
endif

EXTRA_DIST = $(pamd_files)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	chfn \
	chsh \
	login \
	su
