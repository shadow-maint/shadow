
EXTRA_DIST = \
	.indent.pro

ubindir = $(exec_prefix)/bin
usbindir = $(exec_prefix)/sbin
suidperms = 4755
sgidperms = 2755

AM_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir) \
	-DLOCALEDIR=\"$(datadir)/locale\" \
	$(ECONF_CPPFLAGS)

AM_CFLAGS = $(LIBBSD_CFLAGS)

# XXX why are login and su in /bin anyway (other than for
# historical reasons)?
#
# if the system is screwed so badly that it can't mount /usr,
# you can (hopefully) boot single user, and then you're root
# so you don't need these programs for recovery.
#
# also /lib/libshadow.so.x.xx (if any) could be moved to /usr/lib
# and installation would be much simpler (just two directories,
# $exec_prefix/bin and $exec_prefix/sbin, no install-data hacks...)

bin_PROGRAMS   =
if WITH_LOGIN
bin_PROGRAMS  += login
endif
sbin_PROGRAMS  =
if WITH_NOLOGIN
sbin_PROGRAMS += nologin
endif
ubin_PROGRAMS  = chage gpasswd passwd
if WITH_FAILLOG
ubin_PROGRAMS += faillog
endif
if WITH_CHFN
ubin_PROGRAMS += chfn
endif
if WITH_CHSH
ubin_PROGRAMS += chsh
endif
if WITH_NEWGRP
ubin_PROGRAMS += newgrp
endif
if ENABLE_SUBIDS
ubin_PROGRAMS += newgidmap newuidmap
endif
if ENABLE_LASTLOG
ubin_PROGRAMS += lastlog
endif
if WITH_SU
bin_PROGRAMS  += su
endif
usbin_PROGRAMS = \
	chgpasswd \
	chpasswd \
	groupadd \
	groupdel \
	groupmod \
	grpck \
	grpconv \
	grpunconv \
	newusers \
	pwck \
	pwconv \
	pwunconv \
	useradd \
	userdel \
	usermod

if WITH_VIPW
usbin_PROGRAMS += vipw
endif

# sulogin from sysvinit
noinst_PROGRAMS =
if WITH_SULOGIN
noinst_PROGRAMS += sulogin
endif

suidusbins     =
suidbins       =
suidubins      = chage gpasswd
if WITH_CHFN
suidubins     += chfn
endif
if WITH_CHSH
suidubins     += chsh
endif
if WITH_NEWGRP
suidubins     += newgrp
endif
if WITH_SU
suidbins      += su
endif
if !WITH_TCB
suidubins += passwd
endif
if ENABLE_SUBIDS
if !FCAPS
suidubins += newgidmap newuidmap
endif
endif

if WITH_TCB
shadowsgidubins = passwd
endif

LDADD          = $(INTLLIBS) \
		 $(top_builddir)/lib/libshadow.la \
		 $(LIBTCB)

if USE_PAM
LIBCRYPT_NOPAM =
else
LIBCRYPT_NOPAM = $(LIBCRYPT)
endif

chage_LDADD    = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
newuidmap_LDADD    = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
newgidmap_LDADD    = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
chfn_LDADD     = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT_NOPAM) $(LIBSKEY) $(LIBMD) $(LIBECONF)
chgpasswd_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT) $(LIBECONF)
chsh_LDADD     = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT_NOPAM) $(LIBSKEY) $(LIBMD) $(LIBECONF)
chpasswd_LDADD = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT) $(LIBECONF) -ldl
gpasswd_LDADD  = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT) $(LIBECONF)
groupadd_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
groupdel_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
groupmod_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF) -ldl
grpck_LDADD    = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
grpconv_LDADD  = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
grpunconv_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
lastlog_LDADD   = $(LDADD) $(LIBAUDIT) $(LIBECONF)
login_SOURCES  = \
	login.c \
	login_nopam.c
login_LDADD    = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBCRYPT_NOPAM) $(LIBSKEY) $(LIBMD) $(LIBECONF) $(LIBSELINUX)
newgrp_LDADD   = $(LDADD) $(LIBAUDIT) $(LIBCRYPT) $(LIBECONF)
newusers_LDADD = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT) $(LIBECONF) -ldl
nologin_LDADD  =
passwd_LDADD   = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBSELINUX) $(LIBCRYPT_NOPAM) $(LIBECONF) -ldl
pwck_LDADD     = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
pwconv_LDADD   = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
pwunconv_LDADD = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)
su_SOURCES     = \
	su.c \
	suauth.c
su_LDADD       = $(LDADD) $(LIBPAM) $(LIBAUDIT) $(LIBCRYPT_NOPAM) $(LIBSKEY) $(LIBMD) $(LIBECONF) $(LIBSELINUX)
sulogin_LDADD  = $(LDADD) $(LIBCRYPT) $(LIBECONF)
useradd_LDADD  = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBSEMANAGE) $(LIBACL) $(LIBECONF) -ldl
userdel_LDADD  = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBSEMANAGE) $(LIBECONF) -ldl
usermod_LDADD  = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBSEMANAGE) $(LIBACL) $(LIBECONF) -ldl
vipw_LDADD     = $(LDADD) $(LIBAUDIT) $(LIBSELINUX) $(LIBECONF)

install-am: all-am
	$(MAKE) $(AM_MAKEFLAGS) install-exec-am install-data-am
if WITH_NEWGRP
	ln -sf newgrp	$(DESTDIR)$(ubindir)/sg
endif
if WITH_VIPW
	ln -sf vipw	$(DESTDIR)$(usbindir)/vigr
endif
	set -e; for i in $(suidbins); do \
		chmod $(suidperms) $(DESTDIR)$(bindir)/$$i; \
	done
	set -e; for i in $(suidubins); do \
		chmod $(suidperms) $(DESTDIR)$(ubindir)/$$i; \
	done
	set -e; for i in $(suidusbins); do \
		chmod $(suidperms) $(DESTDIR)$(usbindir)/$$i; \
	done
if WITH_TCB
	set -e; for i in $(shadowsgidubins); do \
		chown root:shadow $(DESTDIR)$(ubindir)/$$i; \
		chmod $(sgidperms) $(DESTDIR)$(ubindir)/$$i; \
	done
endif
if ENABLE_SUBIDS
if FCAPS
	setcap cap_setuid+ep $(DESTDIR)$(ubindir)/newuidmap
	setcap cap_setgid+ep $(DESTDIR)$(ubindir)/newgidmap
endif

bin_PROGRAMS    +=  getsubids
noinst_PROGRAMS +=  get_subid_owners \
					new_subid_range \
					free_subid_range \
					check_subid_range

MISCLIBS = \
	$(LIBAUDIT) \
	$(LIBSELINUX) \
	$(LIBSEMANAGE) \
	$(LIBCRYPT_NOPAM) \
	$(LIBSKEY) \
	$(LIBMD) \
	$(LIBECONF) \
	$(LIBCRYPT) \
	$(LIBTCB)

getsubids_LDADD = \
	$(top_builddir)/lib/libshadow.la \
	$(top_builddir)/libsubid/libsubid.la \
	$(MISCLIBS) -ldl

getsubids_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir) \
	-I$(top_builddir)/libsubid

get_subid_owners_LDADD = \
	$(top_builddir)/lib/libshadow.la \
	$(top_builddir)/libsubid/libsubid.la \
	$(MISCLIBS) -ldl

get_subid_owners_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir) \
	-I$(top_builddir)/libsubid

new_subid_range_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir) \
	-I$(top_builddir)/libsubid

new_subid_range_LDADD = \
	$(top_builddir)/lib/libshadow.la \
	$(top_builddir)/libsubid/libsubid.la \
	$(MISCLIBS) -ldl

free_subid_range_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir) \
	-I$(top_builddir)/libsubid

free_subid_range_LDADD = \
	$(top_builddir)/lib/libshadow.la \
	$(top_builddir)/libsubid/libsubid.la \
	$(MISCLIBS) -ldl

check_subid_range_CPPFLAGS = \
	-I$(top_srcdir)/lib \
	-I$(top_srcdir)

check_subid_range_LDADD = \
	$(top_builddir)/lib/libshadow.la \
	$(MISCLIBS) -ldl
endif
