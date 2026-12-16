"""
Test chpasswd
"""

from __future__ import annotations

import pytest

from framework.misc import days_since_epoch
from framework.roles.shadow import Shadow
from framework.topology import KnownTopology
from framework.utils.password import Algorithm


@pytest.mark.topology(KnownTopology.Shadow)
def test_chpasswd__change_passwords_interactive(shadow: Shadow):
    """
    :title: Change multiple user passwords interactive
    :setup:
        1. Create test users
    :steps:
        1. Change user passwords using chpasswd interactively
        2. Check the users' shadow entries
    :expectedresults:
        1. Users' passwords are changed
        2. Users' shadow entries are correct
    :customerscenario: False
    """
    shadow.useradd("tuser1")
    shadow.useradd("tuser2")

    passwords_data = "tuser1:Secret123\ntuser2:Secret456"
    shadow.chpasswd(passwords_data=passwords_data)

    shadow_entry1 = shadow.tools.getent.shadow("tuser1")
    assert shadow_entry1 is not None, "tuser1 should be found"
    assert shadow_entry1.name == "tuser1", "Incorrect username"
    assert shadow_entry1.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry1.password)
    assert shadow_entry1.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry1.max_days == 99999, "Incorrect max days"
    assert shadow_entry1.warn_days == 7, "Incorrect warn days"

    shadow_entry2 = shadow.tools.getent.shadow("tuser2")
    assert shadow_entry2 is not None, "tuser2 should be found"
    assert shadow_entry2.name == "tuser2", "Incorrect username"
    assert shadow_entry2.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry2.password)
    assert shadow_entry2.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry2.max_days == 99999, "Incorrect max days"
    assert shadow_entry2.warn_days == 7, "Incorrect warn days"


@pytest.mark.topology(KnownTopology.Shadow)
def test_chpasswd__change_passwords_from_file(shadow: Shadow):
    """
    :title: Change multiple user passwords from file
    :setup:
        1. Create test users and password file
    :steps:
        1. Change user passwords using chpasswd from file
        2. Check the users' shadow entries
    :expectedresults:
        1. Users' passwords are changed
        2. Users' shadow entries are correct
    :customerscenario: False
    """
    shadow.useradd("tuser1")
    shadow.useradd("tuser2")

    temp_file = "/tmp/test_chpasswd_data.txt"
    passwords_data = "tuser1:Secret123\ntuser2:Secret456"
    shadow.fs.write(temp_file, passwords_data)
    shadow.chpasswd(file=temp_file)

    shadow_entry1 = shadow.tools.getent.shadow("tuser1")
    assert shadow_entry1 is not None, "tuser1 should be found"
    assert shadow_entry1.name == "tuser1", "Incorrect username"
    assert shadow_entry1.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry1.password)
    assert shadow_entry1.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry1.max_days == 99999, "Incorrect max days"
    assert shadow_entry1.warn_days == 7, "Incorrect warn days"

    shadow_entry2 = shadow.tools.getent.shadow("tuser2")
    assert shadow_entry2 is not None, "tuser2 should be found"
    assert shadow_entry2.name == "tuser2", "Incorrect username"
    assert shadow_entry2.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry2.password)
    assert shadow_entry2.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry2.max_days == 99999, "Incorrect max days"
    assert shadow_entry2.warn_days == 7, "Incorrect warn days"


@pytest.mark.topology(KnownTopology.Shadow)
def test_chpasswd__same_password_gets_different_salts(shadow: Shadow):
    """
    :title: Users given the same password in one run get different salts
    :setup:
        1. Create test users
    :steps:
        1. Set the same password for both users in one chpasswd run,
           with -c so that chpasswd hashes the passwords itself
        2. Compare the salts of the users' shadow entries
    :expectedresults:
        1. Users' passwords are changed
        2. The salts differ, so the hashes differ too
    :customerscenario: False
    """
    shadow.useradd("tuser1")
    shadow.useradd("tuser2")

    passwords_data = "tuser1:Secret123\ntuser2:Secret123"
    shadow.chpasswd("-c SHA512", passwords_data=passwords_data)

    shadow_entry1 = shadow.tools.getent.shadow("tuser1")
    shadow_entry2 = shadow.tools.getent.shadow("tuser2")
    assert shadow_entry1 is not None and shadow_entry1.password is not None, "tuser1 should have a password"
    assert shadow_entry2 is not None and shadow_entry2.password is not None, "tuser2 should have a password"
    shadow.tools.password.assert_hash(shadow_entry1.password, Algorithm.SHA512)
    shadow.tools.password.assert_hash(shadow_entry2.password, Algorithm.SHA512)

    salt1 = shadow_entry1.password.split("$")[2]
    salt2 = shadow_entry2.password.split("$")[2]
    assert salt1 != salt2, "Each user should get its own salt"
    assert shadow_entry1.password != shadow_entry2.password, "Same password should not give the same hash"


@pytest.mark.topology(KnownTopology.Shadow)
def test_chpasswd__optind_reset_after_process_flags(shadow: Shadow):
    """
    :title: chpasswd options are still parsed after -c
    :setup:
        1. Create a prefix tree with passwd/shadow/group files containing a test user
    :steps:
        1. Run chpasswd with -c SHA256 and --prefix
        2. Read the test user's shadow entry from the prefix tree
    :expectedresults:
        1. chpasswd succeeds
        2. Password in the prefix shadow file is hashed with SHA256, proving
           that --prefix was parsed after -c (optind was reset)
    :customerscenario: True
    """
    prefix = "/tmp/chpasswd_prefix"
    shadow.fs.mkdir(f"{prefix}/etc")
    shadow.fs.write(f"{prefix}/etc/passwd", "tuser1:x:1001:1001::/home/tuser1:/bin/bash\n", dedent=False)
    shadow.fs.write(f"{prefix}/etc/shadow", "tuser1:!:19000:0:99999:7:::\n", dedent=False)
    shadow.fs.write(f"{prefix}/etc/group", "tuser1:x:1001:\n", dedent=False)
    shadow.fs.chmod(f"{prefix}/etc/shadow", "600")

    passwords_data = "tuser1:Secret123"
    shadow.chpasswd(
        f"-c SHA256 --prefix {prefix}",
        passwords_data=passwords_data,
    )

    shadow_entry = shadow.tools.getent.shadow("tuser1", shadow_file=f"{prefix}/etc/shadow")
    assert shadow_entry is not None, "tuser1 should be found in the prefix shadow file"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry.password, Algorithm.SHA256)
