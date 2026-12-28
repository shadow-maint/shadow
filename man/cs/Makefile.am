
mandir = @mandir@/cs

man_MANS = \
	man1/gpasswd.1 \
	man8/groupadd.8 \
	man8/groupdel.8 \
	man8/groupmod.8 \
	man8/grpck.8 \
	man5/gshadow.5 \
	man5/passwd.5 \
	man5/shadow.5

if WITH_FAILLOG
man_MANS += man5/faillog.5 man8/faillog.8
endif

if WITH_NOLOGIN
man_MANS += man8/nologin.8
endif

if WITH_SU
man_MANS += man1/su.1
endif

if WITH_VIPW
man_MANS += man8/vipw.8
endif

if ENABLE_LASTLOG
man_MANS += man8/lastlog.8
endif

EXTRA_DIST = $(man_MANS)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/su.1 \
	man5/faillog.5 \
	man8/faillog.8 \
	man8/nologin.8 \
	man8/vipw.8
