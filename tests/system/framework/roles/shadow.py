"""shadow multihost role."""

from __future__ import annotations

import shlex
from typing import Dict, Tuple

from pytest_mh.conn import ProcessLogLevel, ProcessResult

from ..hosts.shadow import KeyValueFileConfig, ShadowHost
from ..misc.errors import ExpectScriptError
from .base import BaseLinuxRole

__all__ = [
    "Shadow",
]

DEFAULT_INTERACTIVE_TIMEOUT: int = 60
"""Default timeout for interactive sessions."""


class Shadow(BaseLinuxRole[ShadowHost]):
    """
    shadow role.

    Provides unified Python API for managing and testing shadow.
    """

    def __init__(self, *args, **kwargs) -> None:
        """
        Set up the environment.
        """
        super().__init__(*args, **kwargs)
        self.login_defs: KeyValueFileConfig = KeyValueFileConfig(self.host, "/etc/login.defs", " ").postpone_setup()
        self.useradd_defaults: KeyValueFileConfig = KeyValueFileConfig(
            self.host, "/etc/default/useradd", "="
        ).postpone_setup()

    def teardown(self) -> None:
        """
        Detect file mismatches before cleaning up the environment.
        """
        self.host.detect_file_mismatches()
        """
        Clean up the environment.
        """
        super().teardown()

    def _parse_args(self, args) -> Dict[str, str]:
        if not args or not args[0]:
            return {"name": ""}

        args_list = shlex.split(args[0])
        name = args_list[-1] if args_list else ""

        return {"name": name}

    def _has_non_interactive_passwd_flags(self, args_str: str) -> bool:
        non_interactive_flags = [
            "--delete",
            "-d",
            "--expire",
            "-e",
            "--lock",
            "-l",
            "--unlock",
            "-u",
            "--status",
            "-S",
            "--mindays",
            "-n",
            "--maxdays",
            "-x",
            "--warndays",
            "-w",
            "--inactive",
            "-i",
            "--help",
            "-h",
        ]
        return any(flag in args_str for flag in non_interactive_flags)

    def _passwd_as_root(self, *args, new_password: str | None = None) -> ProcessResult:
        args_dict = self._parse_args(args)
        self.logger.info(f'Running passwd for user "{args_dict["name"]}" as root on {self.host.hostname}')

        if "--stdin" in args[0]:
            if new_password is None:
                raise ValueError("new_password is required when running passwd as a regular user")

            cmd = self.host.conn.run(
                f"echo '{new_password}' | passwd --stdin {args[0]}", log_level=ProcessLogLevel.Error
            )
        elif self._has_non_interactive_passwd_flags(args[0]):
            cmd = self.host.conn.run(f"passwd {args[0]}", log_level=ProcessLogLevel.Error)
        else:
            if new_password is None:
                raise ValueError("new_password is required for interactive password change")
            result = self.host.conn.expect(
                rf"""
                set timeout {DEFAULT_INTERACTIVE_TIMEOUT}
                set prompt "\[#\$>\] $"

                spawn passwd {args[0]}

                expect {{
                    -re "New.*password.*:" {{send "{new_password}\n"}}
                    timeout {{puts "expect result: Timeout waiting for new password prompt"; exit 201}}
                    eof {{puts "expect result: Unexpected end of file"; exit 202}}
                }}

                expect {{
                    -re "Retype.*password.*:" {{send "{new_password}\n"}}
                    -re "Re-enter.*password.*:" {{send "{new_password}\n"}}
                    -re $prompt {{}}
                    timeout {{puts "expect result: Timeout waiting for retype password prompt"; exit 201}}
                    eof {{puts "expect result: Unexpected end of file"; exit 202}}
                }}

                expect {{
                    -re $prompt {{}}
                    timeout {{puts "expect result: Timeout waiting for final prompt"; exit 201}}
                    eof {{exit 0}}
                }}

                exit 0
                """,
                verbose=False,
            )

            if result.rc > 200:
                raise ExpectScriptError(result.rc)

            cmd = result

        self.host.discard_file("/etc/shadow")

        return cmd

    def _passwd_as_user(
        self, *args, run_as: str, old_password: str | None = None, new_password: str | None = None
    ) -> ProcessResult:
        if old_password is None:
            raise ValueError("old_password is required when running passwd as a regular user")
        if new_password is None:
            raise ValueError("new_password is required when running passwd as a regular user")

        self.logger.info(f'Running passwd as user "{run_as}" on {self.host.hostname}')

        result = self.host.conn.expect(
            rf"""
            set timeout {DEFAULT_INTERACTIVE_TIMEOUT}
            set prompt "\[#\$>\] $"

            spawn su - {run_as}
            expect {{
                -re $prompt {{send "passwd{' ' + args[0] if args else ''}\n"}}
                timeout {{puts "expect result: Timeout waiting for su prompt"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            expect {{
                -re "Current.* password.*:" {{send "{old_password}\n"}}
                -re "Old password.*:" {{send "{old_password}\n"}}
                timeout {{puts "expect result: Timeout waiting for password prompt"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            expect {{
                -re "New.*password.*:" {{send "{new_password}\n"}}
                -re "Retype.*password.*:" {{send "{new_password}\n"}}
                -re $prompt {{}}
                timeout {{puts "expect result: Timeout waiting for new password prompt"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            expect {{
                -re "Retype.*password.*:" {{send "{new_password}\n"}}
                -re "Re-enter.*password.*:" {{send "{new_password}\n"}}
                -re $prompt {{}}
                timeout {{puts "expect result: Timeout waiting for retype password prompt"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            expect {{
                -re $prompt {{send "exit\n"}}
                timeout {{puts "expect result: Timeout waiting for final prompt"; exit 201}}
                eof {{}}
            }}

            expect {{
                eof {{exit 0}}
                timeout {{exit 201}}
            }}
            """,
            verbose=False,
        )

        if result.rc > 200:
            raise ExpectScriptError(result.rc)

        self.host.discard_file("/etc/shadow")

        return result

    def useradd(self, *args) -> ProcessResult:
        """
        Create user.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Creating user "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("useradd " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")
        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")
        self.host.discard_file("/etc/subuid")
        self.host.discard_file("/etc/subgid")

        return cmd

    def usermod(self, *args) -> ProcessResult:
        """
        Modify user.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Modifying user "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("usermod " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")
        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")
        self.host.discard_file("/etc/subuid")
        self.host.discard_file("/etc/subgid")

        return cmd

    def userdel(self, *args) -> ProcessResult:
        """
        Delete user.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Deleting user "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("userdel " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")
        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")
        self.host.discard_file("/etc/subuid")
        self.host.discard_file("/etc/subgid")

        return cmd

    def groupadd(self, *args) -> ProcessResult:
        """
        Create group.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Creating group "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("groupadd " + (args[0] if args else ""), log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def groupmod(self, *args) -> ProcessResult:
        """
        Modify group.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Modifying group "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("groupmod " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def groupdel(self, *args) -> ProcessResult:
        """
        Delete group.
        """
        args_dict = self._parse_args(args)
        self.logger.info(f'Deleting group "{args_dict["name"]}" on {self.host.hostname}')
        cmd = self.host.conn.run("groupdel " + (args[0] if args else ""), log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def chage(self, *args) -> ProcessResult:
        """
        Change user password expiry information.
        """
        args_dict = self._parse_args(args)
        self.logger.info(
            f'Changing user password expiry information on user "{args_dict["name"]}" on {self.host.hostname}'
        )
        cmd = self.host.conn.run("chage " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")

        return cmd

    def newusers(self, *args, users_data: str | None = None) -> ProcessResult:
        """
        Update or create new users in batch.

        Updates or creates multiple users by reading account information in passwd
        format. If `users_data` is provided, it's passed via stdin and takes
        precedence; otherwise, the command reads from a file specified in `args`.
        """
        if users_data:
            cmd_args = " ".join(args)
            self.logger.info(f"Creating users from stdin on {self.host.hostname}")
            cmd = self.host.conn.run(f"echo '{users_data}' | newusers {cmd_args}", log_level=ProcessLogLevel.Error)
        else:
            args_dict = self._parse_args(args)
            self.logger.info(f'Creating users from "{args_dict["name"]}" on {self.host.hostname}')
            cmd = self.host.conn.run("newusers " + args[0], log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")
        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")
        self.host.discard_file("/etc/subuid")
        self.host.discard_file("/etc/subgid")

        return cmd

    def newgrp(self, *args, run_as: str = "root") -> Tuple[ProcessResult, int]:
        """
        Log in to a new group.

        The newgrp command is used to change the current group ID during a login session.
        Returns the process result and the group ID after the change.
        """
        args_dict = self._parse_args(args)

        self.logger.info(f'Changing {run_as} to group "{args_dict["name"]}" on {self.host.hostname}')

        # Use expect to handle the interactive newgrp session
        result = self.host.conn.expect(
            rf"""
            set timeout {DEFAULT_INTERACTIVE_TIMEOUT}
            set prompt "\[#\$>\] $"

            if {{ "{run_as}" eq "root" }} {{
                spawn newgrp {args[0]}
            }} else {{
                spawn su - {run_as}
                expect {{
                    -re $prompt {{send "newgrp {args[0]}\n"}}
                    timeout {{puts "expect result: Timeout waiting for su prompt"; exit 201}}
                    eof {{puts "expect result: Unexpected end of file"; exit 202}}
                }}
            }}

            expect {{
                -re $prompt {{send "id -g\n"}}
                timeout {{puts "expect result: Timeout waiting for newgrp prompt"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            expect {{
                -re "(\[0-9\]+)" {{
                    set gid $expect_out(1,string)
                    send "exit\n"
                    puts "newgrp_gid:$gid"
                }}
                timeout {{puts "expect result: Timeout waiting for id output"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            if {{ "{run_as}" ne "root" }} {{
                expect {{
                    -re $prompt {{
                        send "exit\n"
                    }}
                    timeout {{puts "expect result: Timeout waiting for original su prompt"; exit 201}}
                }}
            }}

            expect {{
                eof {{exit 0}}
                timeout {{exit 201}}
            }}
            """,
            verbose=False,
        )

        if result.rc > 200:
            raise ExpectScriptError(result.rc)

        gid_line = None
        for line in result.stdout_lines:
            if "newgrp_gid:" in line:
                gid_line = line
                break

        if gid_line is None:
            raise ValueError("Current GID is required for newgrp")

        current_gid = int(gid_line.split(":")[1])

        return result, current_gid

    def passwd(
        self, *args, run_as: str = "root", old_password: str | None = None, new_password: str | None = None
    ) -> ProcessResult:
        """
        Change user password.

        The passwd command changes passwords for user accounts. When run as root,
        it can change any user's password without prompting for the old password.
        When run as a regular user, it requires the old and new password.
        """
        if run_as == "root":
            return self._passwd_as_root(*args, new_password=new_password)
        else:
            return self._passwd_as_user(*args, run_as=run_as, old_password=old_password, new_password=new_password)

    def chpasswd(self, *args, passwords_data: str | None = None, file: str | None = None) -> ProcessResult:
        """
        Update passwords in batch.

        Updates user passwords in batch by reading username:password pairs.
        If `passwords_data` is provided, this data is used to simulate an interactive prompt.
        Otherwise, the command reads from a file specified in `file`.
        """
        cmd_args = " ".join(args)

        if passwords_data:
            self.logger.info(f"Running chpasswd interactively on {self.host.hostname}")
            cmd = self.host.conn.run(f"echo '{passwords_data}' | chpasswd {cmd_args}", log_level=ProcessLogLevel.Error)
        else:
            self.logger.info(f"Running chpasswd from file on {self.host.hostname}")
            cmd = self.host.conn.run(f"chpasswd {cmd_args} < {file}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/shadow")

        return cmd

    def gpasswd(self, *args, run_as: str = "root") -> ProcessResult:
        """
        Administer group passwords and membership.

        Groups can have administrators, members, and passwords.
        """
        args_dict = self._parse_args(args)

        if run_as == "root":
            self.logger.info(f'Administering group "{args_dict["name"]}" as root on {self.host.hostname}')
            cmd = self.host.conn.run("gpasswd " + args[0], log_level=ProcessLogLevel.Error)
        else:
            self.logger.info(f'Administering group "{args_dict["name"]}" as user "{run_as}" on {self.host.hostname}')
            cmd = self.host.conn.run(f"su - {run_as} -c 'gpasswd {args[0]}'", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def chgpasswd(self, *args, passwords_data: str | None = None, file: str | None = None) -> ProcessResult:
        """
        Update group passwords in batch.

        Updates group passwords in batch by reading groupname:password pairs.
        If `passwords_data` is provided, this data is used to simulate an interactive prompt.
        Otherwise, the command reads from a file specified in `file`.
        """
        cmd_args = " ".join(args)

        if passwords_data:
            self.logger.info(f"Running chgpasswd interactively on {self.host.hostname}")
            cmd = self.host.conn.run(
                f"echo '{passwords_data}' | chgpasswd {cmd_args}", log_level=ProcessLogLevel.Error
            )
        else:
            self.logger.info(f"Running chgpasswd from file on {self.host.hostname}")
            cmd = self.host.conn.run(f"chgpasswd {cmd_args} < {file}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def vipw(self, *args, editor_script: str | None = None) -> ProcessResult:
        """
        Safely edit password, group, shadow or gshadow files.

        If `editor_script` is provided, this script to run in the editor.
        Otherwise, the editor will exit immediately without making changes.
        """
        cmd_args = " ".join(args)

        if "g" in cmd_args:
            if "s" in cmd_args:
                file_to_discard = "/etc/gshadow"
            else:
                file_to_discard = "/etc/group"
        else:
            if "s" in cmd_args:
                file_to_discard = "/etc/shadow"
            else:
                file_to_discard = "/etc/passwd"

        self.logger.info(f"Running vipw on file {file_to_discard} on {self.host.hostname}")

        commands = editor_script.split("\n") if editor_script else [":q!"]

        command_script = ""
        for i, cmd in enumerate(commands):
            if cmd.strip():
                is_insert_command = cmd.strip() in ["Go", "o", "O", "i", "I", "a", "A"]

                if is_insert_command:
                    command_script += f"""
                        # Send command {i + 1}: {cmd[:30]}... (insert mode)
                        send "{cmd}\\r"
                        sleep 0.1
                        """
                elif cmd.strip().startswith(":"):
                    command_script += f"""
                        # Send command {i + 1}: {cmd[:30]}... (command mode)
                        send "\\033"
                        sleep 0.1
                        send "{cmd}\\r"
                        sleep 0.1
                        """
                else:
                    command_script += f"""
                        # Send command {i + 1}: {cmd[:30]}...
                        send "{cmd}\\r"
                        sleep 0.1
                        """

        result = self.host.conn.expect(
            rf"""
            set timeout {DEFAULT_INTERACTIVE_TIMEOUT}
            set prompt "\[#\$>\] $"

            spawn env EDITOR=vi TERM=dumb LC_ALL=C vipw {cmd_args}

            expect {{
                -re ":" {{}}
                -re "~" {{}}
                -re "lines" {{}}
                -re "entering" {{}}
                timeout {{puts "expect result: Timeout waiting for editor"; exit 201}}
                eof {{puts "expect result: Unexpected end of file"; exit 202}}
            }}

            sleep 0.2
            {command_script}

            expect {{
                -re $prompt {{}}
                timeout {{puts "expect result: Timeout waiting for vipw to finish"; exit 201}}
                eof {{exit 0}}
            }}

            exit 0
            """,
            verbose=False,
        )

        if result.rc > 200:
            raise ExpectScriptError(result.rc)

        self.host.discard_file(file_to_discard)

        return result

    def pwconv(self, *args) -> ProcessResult:
        """
        Convert passwd file to shadow password format.
        """
        cmd_args = " ".join(args) if args else ""
        self.logger.info(f"Converting passwd file to shadow format on {self.host.hostname}")
        cmd = self.host.conn.run(f"pwconv {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")

        return cmd

    def pwunconv(self, *args) -> ProcessResult:
        """
        Convert shadow password format back to passwd file.
        """
        cmd_args = " ".join(args) if args else ""
        self.logger.info(f"Converting shadow format back to passwd on {self.host.hostname}")
        cmd = self.host.conn.run(f"pwunconv {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")

        return cmd

    def grpconv(self, *args) -> ProcessResult:
        """
        Convert group file to shadow group format.
        """
        cmd_args = " ".join(args) if args else ""
        self.logger.info(f"Converting group file to shadow format on {self.host.hostname}")
        cmd = self.host.conn.run(f"grpconv {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def grpunconv(self, *args) -> ProcessResult:
        """
        Convert shadow group format back to group file.
        """
        cmd_args = " ".join(args) if args else ""
        self.logger.info(f"Converting shadow group format back to group on {self.host.hostname}")
        cmd = self.host.conn.run(f"grpunconv {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd

    def pwck(self, *args) -> ProcessResult:
        """
        Verify the integrity of password files.

        The pwck command verifies that all entries in /etc/passwd and /etc/shadow
        have the proper format and contain valid data.
        """
        cmd_args = " ".join(args)
        self.logger.info(f"Running pwck on {self.host.hostname}")
        cmd = self.host.conn.run(f"pwck {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/passwd")
        self.host.discard_file("/etc/shadow")

        return cmd

    def grpck(self, *args) -> ProcessResult:
        """
        Verify the integrity of group files.

        The grpck command verifies that all entries in /etc/group and /etc/gshadow
        have the proper format and contain valid data.
        """
        cmd_args = " ".join(args)
        self.logger.info(f"Running grpck on {self.host.hostname}")
        cmd = self.host.conn.run(f"grpck {cmd_args}", log_level=ProcessLogLevel.Error)

        self.host.discard_file("/etc/group")
        self.host.discard_file("/etc/gshadow")

        return cmd
