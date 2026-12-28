# This is a dummy Makefile.am to get automake work flawlessly,
# and also cooperate to make a distribution for `make dist'

sysconf_DATA = login.defs

defaultdir = $(sysconfdir)/default
default_DATA =

nonpam_files =

if WITH_LOGIN_OR_SU
nonpam_files += limits
endif
if WITH_LOGIN
nonpam_files += login.access
endif

if !USE_PAM
nonpamdir = $(sysconfdir)
nonpam_DATA = $(nonpam_files)
endif

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST = \
	limits \
	login.access \
	$(sysconf_DATA) \
	$(default_DATA)

SUBDIRS = pam.d shadow-maint
