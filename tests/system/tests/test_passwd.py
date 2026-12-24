"""
Test passwd
"""

from __future__ import annotations

import pytest
from pytest_mh.conn import ProcessError

from framework.misc import days_since_epoch
from framework.roles.shadow import Shadow
from framework.topology import KnownTopology
from framework.utils.tools import PasswdStatusEntry


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__change_password_as_root_with_stdin(shadow: Shadow):
    """
    :title: Change user password as root using stdin
    :setup:
        1. Create test user
    :steps:
        1. Change user password as root using --stdin flag
        2. Check the user's shadow entry
    :expectedresults:
        1. User's password is changed
        2. User's shadow entry is correct
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--stdin tuser", new_password="Secret123")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry.password)
    assert shadow_entry.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry.max_days == 99999, "Incorrect max days"
    assert shadow_entry.warn_days == 7, "Incorrect warn days"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__change_password_as_root_interactive(shadow: Shadow):
    """
    :title: Change user password as root in interactive mode
    :setup:
        1. Create test user
    :steps:
        1. Change user password as root in interactive mode
        2. Check the user's shadow entry
    :expectedresults:
        1. User's password is changed
        2. User's shadow entry is correct
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("tuser", new_password="Secret123")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry.password)
    assert shadow_entry.last_changed == days_since_epoch(), "Incorrect last changed"
    assert shadow_entry.max_days == 99999, "Incorrect max days"
    assert shadow_entry.warn_days == 7, "Incorrect warn days"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__lock_password(shadow: Shadow):
    """
    :title: Lock user password
    :setup:
        1. Create test user
    :steps:
        1. Lock user password using -l flag
        2. Check the user's shadow entry
    :expectedresults:
        1. User's password is locked
        2. User's shadow entry shows locked password (starts with !)
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("-l tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_locked(shadow_entry.password)


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_locked_account(shadow: Shadow):
    """
    :title: Show account status for locked user
    :setup:
        1. Create a test user with password
        2. Lock the user account
    :steps:
        1. Run passwd -S command to check status
    :expectedresults:
        1. Output shows status as 'L' (has locked password)
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("--stdin tuser", new_password="Secret123")
    shadow.passwd("-l tuser")

    result = shadow.passwd("-S tuser")
    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    status = PasswdStatusEntry.FromOutput(result.stdout)
    assert status.is_locked, f"Expected locked status, got {status.status}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_valid_account(shadow: Shadow):
    """
    :title: Show account status for valid user
    :setup:
        1. Create a test user with password
    :steps:
        1. Run passwd -S command to check account status
    :expectedresults:
        1. Output shows status as 'P' (has usable password)
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("--stdin tuser", new_password="Secret123")

    result = shadow.passwd("-S tuser")
    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    status = PasswdStatusEntry.FromOutput(result.stdout)
    assert status.has_usable_password, f"Expected usable password in status, got {status.status}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_empty_password(shadow: Shadow):
    """
    :title: Show account status for user with empty password
    :setup:
        1. Create a test user
        2. Delete the password
    :steps:
        1. Run passwd -S command to check account status
    :expectedresults:
        1. Output shows status as 'NP' (has no password)
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("-d tuser")

    result = shadow.passwd("-S tuser")
    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    status = PasswdStatusEntry.FromOutput(result.stdout)
    assert status.has_no_password, f"Expected empty password in status, got {status.status}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_no_shadow_file(shadow: Shadow):
    """
    :title: Show account status for user when shadow file doesn't exist
    :setup:
        1. Create a test user
        2. Remove /etc/shadow file
    :steps:
        1. Run passwd -S command to check account status
    :expectedresults:
        1. Command succeeds and shows the user entry
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.fs.rm("/etc/shadow")

    result = shadow.passwd("-S tuser")
    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    status = PasswdStatusEntry.FromOutput(result.stdout)
    assert status.name == "tuser", f"Expected username in output: {result.stdout}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_no_shadow_entry(shadow: Shadow):
    """
    :title: Show account status for user without shadow entry
    :setup:
        1. Create a test user
        2. Remove shadow entry
    :steps:
        1. Run passwd -S command to check account status
    :expectedresults:
        1. Command succeeds and shows the user entry
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.fs.sed("/^tuser:/d", "/etc/shadow")

    result = shadow.passwd("-S tuser")
    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    status = PasswdStatusEntry.FromOutput(result.stdout)
    assert status.name == "tuser", f"Expected username in output: {result.stdout}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__lock_account_no_shadow_entry(shadow: Shadow):
    """
    :title: Lock account when user has no shadow entry
    :setup:
        1. Create a test user
        2. Remove shadow entry manually
    :steps:
        1. Lock password for user
        2. Check shadow entry for user
    :expectedresults:
        1. User password is locked
        2. Shadow entry is found with locked password
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.fs.sed("/^tuser:/d", "/etc/shadow")

    shadow.passwd("-l tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_locked(shadow_entry.password)


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__unlock_password(shadow: Shadow):
    """
    :title: Unlock the locked password for user
    :setup:
        1. Create a test user with password
        2. Lock the password for user
    :steps:
        1. Unlock the locked password
        2. Check shadow entry for user
    :expectedresults:
        1. Password is unlocked
        2. Shadow entry is found with valid password hash
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("--stdin tuser", new_password="Secret123")
    shadow.passwd("-l tuser")

    shadow.passwd("-u tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_hash(shadow_entry.password)


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__unlock_empty_password(shadow: Shadow):
    """
    :title: Unlocking user with empty password fails
    :setup:
        1. Create a test user
        2. Delete the password for user
        3. Lock the user account
    :steps:
        1. Attempt to unlock the user
        2. Check shadow entry for user
    :expectedresults:
        1. passwd command fails with error (cannot unlock passwordless account)
        2. Shadow entry is found without any change
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("-d tuser")
    shadow.passwd("-l tuser")

    with pytest.raises(ProcessError) as exc_info:
        shadow.passwd("-u tuser")

    assert exc_info.value.rc == 3, f"Expected rc=3 (cannot unlock passwordless account), got {exc_info.value.rc}"

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    shadow.tools.password.assert_locked(shadow_entry.password)


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__delete_password(shadow: Shadow):
    """
    :title: Delete the password for user
    :setup:
        1. Create a test user with password
    :steps:
        1. Delete the password for user
        2. Check shadow entry for user
    :expectedresults:
        1. Password is deleted
        2. Shadow entry is found with empty password
    :customerscenario: False
    """
    shadow.useradd("tuser")
    shadow.passwd("--stdin tuser", new_password="Secret123")

    shadow.passwd("-d tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    shadow.tools.password.assert_empty(shadow_entry.password)


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__set_mindays(shadow: Shadow):
    """
    :title: Set minimum days after which password can be changed
    :setup:
        1. Create a test user
    :steps:
        1. Run passwd command to set minimum days
        2. Check the shadow entry
    :expectedresults:
        1. Command runs successfully
        2. Shadow entry has min_days correctly set
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--mindays 10 tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    assert shadow_entry.min_days == 10, f"Expected min_days=10, got {shadow_entry.min_days}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__set_maxdays(shadow: Shadow):
    """
    :title: Set maximum days for which a password is valid
    :setup:
        1. Create a test user
    :steps:
        1. Run passwd command to set maximum days
        2. Check the shadow entry
    :expectedresults:
        1. Command runs successfully
        2. Shadow entry has max_days correctly set
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--maxdays 10 tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    assert shadow_entry.max_days == 10, f"Expected max_days=10, got {shadow_entry.max_days}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__set_warndays(shadow: Shadow):
    """
    :title: Set warning days before a password is expired
    :setup:
        1. Create a test user
    :steps:
        1. Run passwd command to set warning days
        2. Check the shadow entry
    :expectedresults:
        1. Command runs successfully
        2. Shadow entry has warn_days correctly set
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--warndays 10 tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    assert shadow_entry.warn_days == 10, f"Expected warn_days=10, got {shadow_entry.warn_days}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__set_inactive(shadow: Shadow):
    """
    :title: Set inactivity days after password is expired
    :setup:
        1. Create a test user
    :steps:
        1. Run passwd command to set inactive days
        2. Check the shadow entry
    :expectedresults:
        1. Command runs successfully
        2. Shadow entry has inactivity_days correctly set
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--inactive 10 tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    assert shadow_entry.inactivity_days == 10, f"Expected inactivity_days=10, got {shadow_entry.inactivity_days}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__set_expire(shadow: Shadow):
    """
    :title: Set password expiry
    :setup:
        1. Create a test user with password
    :steps:
        1. Run passwd command to set password expiry
        2. Check the shadow entry
    :expectedresults:
        1. Command runs successfully
        2. Shadow entry has expire_days correctly set
    :customerscenario: False
    """
    shadow.useradd("tuser")

    shadow.passwd("--expire tuser")

    shadow_entry = shadow.tools.getent.shadow("tuser")
    assert shadow_entry is not None, "User should be found"
    assert shadow_entry.name == "tuser", "Incorrect username"
    assert shadow_entry.password is not None, "Password should not be None"
    assert shadow_entry.last_changed == 0, f"Expected last_changed=0, got {shadow_entry.last_changed}"


@pytest.mark.topology(KnownTopology.Shadow)
def test_passwd__status_all_accounts(shadow: Shadow):
    """
    :title: Display status for all accounts with -a option
    :setup:
        1. Create two test users
    :steps:
        1. Run passwd command to check status of all accounts
    :expectedresults:
        1. Output contains entries for both users
    :customerscenario: False
    """
    shadow.useradd("tuser1")
    shadow.useradd("tuser2")

    result = shadow.passwd("-S -a")

    assert result.rc == 0, f"Expected rc=0, got {result.rc}"
    assert "tuser1" in result.stdout, f"Expected tuser1 in output: {result.stdout}"
    assert "tuser2" in result.stdout, f"Expected tuser2 in output: {result.stdout}"
