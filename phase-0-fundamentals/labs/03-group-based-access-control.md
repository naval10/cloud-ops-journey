# Lab 03: Linux Shared Directory with Group-Based Access Control

**Date:** 2026-12-22 · **Phase:** 0 (Fundamentals)

A shared directory for a chemistry group: members collaborate inside it, outsiders are blocked, and a non-member can get temporary access with a group password and `newgrp`. The lab compares permanent and temporary group membership and shows how directory permissions draw the boundary.

**Covers:** `useradd`, `groupadd`, `gpasswd` (`-a`, `-A`, group passwords), `newgrp`, `chown`, `chmod` (`770`, setgid, sticky bit), `umask`, `id`, `getent`

## Design

| User | Role | Group membership |
|---|---|---|
| `nicole` | Group administrator, owns the directory | `chemistry` (permanent, admin) |
| `ryan` | Student | `chemistry` (permanent) |
| `brenda` | Outside user | None. Temporary access via `newgrp` only |

| Directory | Owner | Group | Mode |
|---|---|---|---|
| `/srv/chemistry` | `nicole` | `chemistry` | `770`, then `3770` in part 2 |

`770` means owner and group get read, write and enter; everyone else gets nothing.

## Part 1: Basic group access

### 1. Create the users

`useradd` on its own creates no home directory and no password, so the account can't log in. Create them properly:

```bash
sudo useradd -m -s /bin/bash nicole
sudo useradd -m -s /bin/bash ryan
sudo useradd -m -s /bin/bash brenda
sudo passwd nicole    # repeat for ryan and brenda
```

### 2. Create the group and add members

```bash
sudo groupadd chemistry
sudo gpasswd -a nicole chemistry
sudo gpasswd -a ryan chemistry
sudo gpasswd -A nicole chemistry   # make nicole a group administrator
getent group chemistry             # confirm the members
```

`-a` only adds a member. `-A` is what lets Nicole manage the group (add or remove members, set its password) without `sudo`.

> Group membership is read at login. A user who is already logged in when added has to log out and back in (or start a new login shell with `su - ryan`) before `id` shows the new group.

### 3. Create the shared directory

```bash
sudo mkdir /srv/chemistry
sudo chown nicole:chemistry /srv/chemistry
sudo chmod 770 /srv/chemistry
ls -ld /srv/chemistry
```

### 4. Set a group password

```bash
sudo gpasswd chemistry
```

A group password lets a non-member join the group temporarily with `newgrp`.

### Results

| Test | Result |
|---|---|
| Ryan enters `/srv/chemistry`, reads and creates files | ✅ Works, and persists across sessions |
| Nicole enters and manages the directory | ✅ Full access |
| Brenda runs `cd /srv/chemistry` | ❌ `Permission denied` (others have no access under `770`) |
| Brenda runs `newgrp chemistry` and enters the password | ✅ Can read and create files in that shell |
| Brenda runs `exit` | ❌ Back in her original shell, access gone |

**How `newgrp` works:** it starts a *new shell* with `chemistry` as the primary group. `exit` closes that shell and returns Brenda to her original one, which never had the group. Nothing is written to `/etc/group`, so the access is per-shell and never permanent. Running `id` before and after `newgrp` shows it: `gid=` changes to `chemistry` inside the new shell.

<!-- TODO: paste real terminal output here: ls -ld, getent group chemistry, Brenda's Permission denied, id before/after newgrp -->

## Part 2: Making collaboration actually work

Part 1 proves *access*. It doesn't prove *collaboration*, and there's a gap:

A new file gets the creator's **primary** group and the default `umask` of `022`. So when Ryan creates `notes.txt`, it's `ryan:ryan` with mode `644`. Nicole can read it but can't edit it, even though they're both in `chemistry`.

### Fix

```bash
sudo chmod 2770 /srv/chemistry   # setgid: new files inherit the chemistry group
umask 002                        # per user, e.g. in ~/.bashrc: new files are group-writable
sudo chmod 3770 /srv/chemistry   # optional: add the sticky bit so members can only delete their own files
ls -ld /srv/chemistry            # should show drwxrws--T or drwxrws--t
```

| Bit | Mode | Effect on a directory |
|---|---|---|
| setgid | `2xxx` | New files and subdirectories take the directory's group, not the creator's |
| sticky | `1xxx` | Only a file's owner (or root) can delete or rename it |

### Test checklist

- [ ] Ryan creates a file. `ls -l` shows group `chemistry` and mode `664`
- [ ] Nicole edits Ryan's file successfully
- [ ] Nicole tries to delete Ryan's file with the sticky bit set and is refused
- [ ] Nicole adds or removes a member with `gpasswd` without `sudo`

<!-- TODO: paste output from the Part 2 tests -->

## Analysis

| | Permanent membership | Temporary (`newgrp`) |
|---|---|---|
| Stored in | `/etc/group` | Nowhere. Exists only in that shell |
| Lasts | Until removed | Until the shell exits |
| Needs | An admin to add you | The group password |
| Typical use | Day-to-day collaboration | Rare, short-term access |

**A limitation worth knowing about group passwords:** they're a shared secret. Everyone who uses one types the same password, so you can't tell afterwards *who* used it, and revoking one person's access means changing it for everyone. That's why they're rarely used on real systems. In production the same need is usually met with:

- **`sudo` rules**, which are per-user and logged in `/var/log/auth.log`
- **ACLs** (`setfacl` / `getfacl`), to grant one extra user access to one directory without changing groups
- **Central identity** (LDAP, Active Directory, cloud IAM), where group membership is managed and audited in one place

## Takeaways

- Directory permissions control who can get *in*; setgid and `umask` control whether people inside can *work together*.
- `gpasswd -a` adds a member, `gpasswd -A` makes an admin. They're different things.
- Group changes take effect at the next login, so test with a fresh login shell.
- `newgrp` starts a subshell. `exit` ends it, and the access goes with it.
- Know a feature's limits: group passwords work, but they can't be audited.

## Next

Redo the access in Part 2 with ACLs instead of a group password: give Brenda access to `/srv/chemistry` with `setfacl -m u:brenda:rwx`, then compare how easy each approach is to audit and revoke.
