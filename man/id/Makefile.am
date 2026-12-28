
mandir = @mandir@/id

man_MANS = \
	man8/useradd.8

if WITH_CHSH
man_MANS += man1/chsh.1
endif

if WITH_LOGIN
man_MANS += man1/login.1
endif

EXTRA_DIST = $(man_MANS)

# Keep these files in the make dist archive even when their programs
# are disabled.
EXTRA_DIST += \
	man1/chsh.1 \
	man1/login.1
