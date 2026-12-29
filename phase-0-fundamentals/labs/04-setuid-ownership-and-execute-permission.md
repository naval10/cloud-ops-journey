# Lab 04: Linux Special Permissions (SetUID, SetGID and the Sticky Bit)

**Date:** 2026-12-28, updated 2026-12-29 · **Phase:** 0 (Fundamentals)

Linux has three special permission bits. This lab takes a small C program, changes its owner, group and mode one step at a time, and watches who can launch it, which identity it gets, and what that identity can reach.

**Main findings**

- SetUID doesn't need root. The program runs with its **owner's** effective UID, whoever that owner is.
- SetGID changes the effective **group**, not the effective user.
- Neither bit lets anyone launch a program they have no execute permission for.
- The target directory still has to allow the identity the program ends up with.

**Covers:** SetUID, SetGID and sticky bits, octal modes, real vs effective vs saved UID, how `chown` affects SetUID, execute permission by class, SetGID on directories

**Related:** [Delegating access with a setuid binary](04-setuid/) builds a safer SetUID program. [Lab 03](03-group-based-access-control.md) uses SetGID and the sticky bit on a shared directory.

| Topic | Status |
|---|---|
| SetUID ownership and execute permission (Experiments 1 to 4) | Tested |
| SetGID on a program (Experiments 5 to 7) | Tested, including with a user outside the group |
| SetGID on a directory (Experiment 8) | Tested for new files, not yet for new subdirectories |
| Sticky bit (Experiment 9) | Tested: delete refused with the bit on, allowed with it off |

## Lab layout

```
/srv/setuid/
├── ls_private       compiled C program
├── ls_private.c     source code
├── ls_private.sh    shell script
└── private/         three text files
```

`private/` starts as `ryan:ryan`, `drwx------`, so only Ryan can list it through the normal mode bits. Experiment 5 changes that.

**Users:** Ryan owns the program and the directory. Brenda, Nicole and Valentine run it.

## Background

### Mode bits

| Value | Permission | Symbol |
|---|---|---|
| 4 | Read | `r` |
| 2 | Write | `w` |
| 1 | Execute | `x` |

In a four-digit mode, the first digit holds the special bits, followed by owner, group and others. So `4755` is SetUID plus `rwxr-xr-x`.

| Special bit | Example | Meaning |
|---|---|---|
| SetUID (4) | `chmod 4755 file` | Program runs with the owner's effective UID |
| SetGID (2) | `chmod 2755 file` | Program runs with the owning group's effective GID. On a directory, new entries inherit its group |
| Sticky (1) | `chmod 1777 dir` | Restricts deleting or renaming other people's entries in a shared directory |

Lowercase `s` or `t` means the execute bit underneath is also set. Uppercase `S` or `T` means it isn't.

### Process identities

| Identity | Role |
|---|---|
| Real UID | Who launched the program |
| Effective UID | Whose permissions most filesystem checks use |
| Saved UID | A stored identity the process may be able to switch back to |

Groups work the same way, with a real, effective and saved GID.

## The program

```c
#include <stdio.h>
#include <dirent.h>
#include <unistd.h>

int main(void) {
    const char *target = "/srv/setuid/private";
    printf("Running with effective UID: %ld\n", (long)geteuid());
    DIR *dir = opendir(target);
    if (!dir) { perror("Cannot open directory"); return 1; }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) puts(entry->d_name);
    closedir(dir);
    if (seteuid(getuid()) == -1) { perror("seteuid"); return 1; }
    return 0;
}
```

The error check on `seteuid()` was added for this write-up. The program I ran does the same thing without it.

This version is for observing SetUID, not a model to copy. It drops privileges late, and only temporarily. [The companion program](04-setuid/) is the safer version with `setresuid()`.

## Experiments

### 1. Changing the owner removes SetUID

```text
Before: -rwsrwxr-x 1 root ryan ... ls_private
$ sudo chown ryan:ryan /srv/setuid/ls_private
After:  -rwxrwxr-x 1 ryan ryan ... ls_private
```

The `s` disappeared. The next run printed effective UID 1000 and `Cannot open directory: Permission denied`.

- **Before `chown`,** the owner was root, so the program would have run as **root** (UID 0), not as Ryan.
- **After `chown`,** SetUID was gone, so it ran as the user who launched it (UID 1000), who can't read `private/`.

It didn't run as Ryan until Experiment 2.

> **Security finding:** the "before" line, `-rwsrwxr-x root ryan`, is a root-owned SetUID program that Ryan's group can **write to**. If someone in that group could change the code and keep the bit, they would have root. Linux normally clears SetUID when an unprivileged user writes to the file, but that is a safety net, not a reason to leave the mode like this. A SetUID program should be writable only by its owner.

### 2. Turning SetUID back on, with Ryan as the owner

```bash
sudo chmod 4755 /srv/setuid/ls_private
/srv/setuid/ls_private
```

The program printed effective UID **1004** and listed the three files. After switching to Brenda, it printed 1004 again and listed the same files.

UID 1004 is Ryan:

```text
$ id ryan
uid=1004(ryan) gid=1004(ryan) groups=1004(ryan),1005(Chemistry)
```

So Brenda launched the program, but it ran as Ryan. No root ownership was involved. (A later `getent group` shows the group's name as lowercase `chemistry`, so that's the spelling used below.)

### 3. Removing execute permission for others

```text
$ sudo chmod 4700 /srv/setuid/ls_private
$ /srv/setuid/ls_private
-bash: ... Permission denied
```

SetUID was still on, but only the owner could execute the file. The program never started, so SetUID never applied.

### 4. Restoring execute permission for others

```text
$ sudo chmod 4705 /srv/setuid/ls_private
$ /srv/setuid/ls_private
Running with effective UID: 1004
```

Others have `r-x` again, so the launch was allowed and the program ran as Ryan.

### 5. SetGID: a different group, the same user

I changed the program's group to `chemistry` and replaced SetUID with SetGID:

```bash
sudo chgrp chemistry /srv/setuid/ls_private
sudo chmod 2750 /srv/setuid/ls_private      # -rwxr-s--- 1 ryan chemistry
```

Nicole is in `chemistry`, so she could launch it:

```text
Running with effective UID: 1002
Cannot open directory: Permission denied
```

| Identity | Value |
|---|---|
| Real UID | Nicole |
| Effective UID | Nicole. SetGID doesn't change it |
| Effective GID | `chemistry`, assuming SetGID was honoured. The program doesn't print it |

The launch worked and the directory refused. `private/` was still `ryan:ryan` with mode `700`, which gives `chemistry` nothing. So I gave the group access to the directory:

```bash
sudo chgrp chemistry /srv/setuid/private
sudo chmod 750 /srv/setuid/private          # drwxr-x--- 2 ryan chemistry
```

Nicole ran the program again and it listed the files.

> **What this doesn't prove:** Nicole was already in `chemistry`, so her own membership was enough to open the directory. The program would have worked for her without SetGID, and so would a plain `ls /srv/setuid/private`. A real test needs someone **outside** `chemistry` who is still allowed to launch the program. Experiment 7 does that.

### 6. SetGID doesn't decide who can launch

With the program still at `2750`:

| User | Class that applies | Bits | Result |
|---|---|---|---|
| Ryan | Owner | `rwx` | Allowed by the mode, not run |
| Nicole | Group (`chemistry`) | `r-s` | Launched |
| Valentine | Others | `---` | `Permission denied` |

Valentine's result fits an account that isn't in `chemistry`. SetGID would have given the program the `chemistry` group, but only after a launch that was never allowed. It's the same rule as SetUID in Experiment 3.

### 7. Proving SetGID makes the difference

This time Valentine runs the program. Valentine isn't in `chemistry`:

```text
$ getent group | grep -i chemistry
chemistry:x:1005:nicole,ryan
$ id
uid=1000(valentine) gid=1000(valentine) groups=1000(valentine),4(adm),24(cdrom),27(sudo),30(dip),46(plugdev),100(users),101(lxd)
```

**First try: refused with SetGID on and with it off.** `stat` showed why:

```text
-rwxr-sr-x 2755 ryan:ryan /srv/setuid/ls_private
drwx------ 700 ryan:ryan /srv/setuid/private
```

The program's group was `ryan`, so SetGID was handing out the wrong group. The directory was also `700`, which gives no group any access.

**Second try: fix the group and mode, then change only the SetGID bit.**

```bash
sudo chgrp chemistry /srv/setuid/ls_private /srv/setuid/private
sudo chmod 750 /srv/setuid/private
sudo chmod 2755 /srv/setuid/ls_private      # after chgrp, which can clear SetGID
/srv/setuid/ls_private                      # SetGID on
sudo chmod g-s /srv/setuid/ls_private
/srv/setuid/ls_private                      # SetGID off
```

With SetGID on (`-rwxr-sr-x 2755 ryan:chemistry`):

```text
Running with effective UID: 1000
Contents of /srv/setuid/private:
  ..
  supersecretfile2.txt
  supersecretfile3.txt
  supersecretfile.txt
  .
```

With SetGID off:

```text
Running with effective UID: 1000
Cannot open directory: Permission denied
```

Same user, same program, same directory. Only the SetGID bit changed, so the `chemistry` group it lent the program is what opened the directory. The effective UID stayed 1000 both times, which confirms that SetGID changes the group and not the user.

## SetGID on a directory

On a directory, SetGID has a different job: it controls which group new entries get.

```bash
sudo chmod 2770 /srv/shared     # drwxrws---
```

- New files and subdirectories normally take the directory's group instead of the creator's primary group.
- New subdirectories normally get the SetGID bit too, so the behaviour carries on down the tree.
- It sets the *group*, not the group's *permissions*. Whether teammates can edit a new file still depends on `umask`, as [Lab 03](03-group-based-access-control.md) explains.

### 8. Testing SetGID on a directory

Nicole creates one file with SetGID on and one with it off:

```bash
sudo mkdir /srv/sgidtest
sudo chgrp chemistry /srv/sgidtest
sudo chmod 2770 /srv/sgidtest
sudo -u nicole touch /srv/sgidtest/with.txt       # SetGID on
sudo chmod g-s /srv/sgidtest
sudo -u nicole touch /srv/sgidtest/without.txt    # SetGID off
sudo ls -l /srv/sgidtest
```

```text
-rw-r--r-- 1 nicole chemistry 0 Dec 29 11:52 with.txt
-rw-r--r-- 1 nicole nicole    0 Dec 29 11:52 without.txt
```

With SetGID on, the new file took the directory's group. With it off, it took Nicole's own group. Turning the bit off didn't change `with.txt`, because the group is set when a file is created.

Both files are `-rw-r--r--`, so other `chemistry` members can read `with.txt` but not edit it. SetGID chose the group, and the `umask` decided what that group may do.

**Follow-up: making the file editable by the group.** I turned SetGID back on and had Nicole create a file with `umask 0002`:

```bash
sudo chmod 2770 /srv/sgidtest
sudo -u nicole sh -c 'umask; umask 0002; touch /srv/sgidtest/team.txt'
sudo ls -l /srv/sgidtest/team.txt
sudo -u ryan sh -c 'echo "edited by ryan" >> /srv/sgidtest/team.txt'
sudo cat /srv/sgidtest/team.txt
```

```text
0022
-rw-rw-r-- 1 nicole chemistry 0 Dec 29 11:56 /srv/sgidtest/team.txt
edited by ryan
```

The first line is the `umask` Nicole's command started with. `0022` removes group write, which explains why `with.txt` was read-only for the group. With `0002`, the new file was group-writable, and Ryan could edit it as a member of `chemistry`.

So a shared folder needs both: SetGID for the right group, and a `umask` that leaves group write on.

## The sticky bit

Deleting a file is a change to the **directory**, not to the file. In a shared directory without the sticky bit, anyone with write and execute permission on the directory can delete other people's files.

```bash
sudo chmod 1777 /srv/shared     # drwxrwxrwt on a directory with no SetGID
```

With the sticky bit on, only these can delete or rename an entry:

- the file's owner
- the directory's owner
- a suitably privileged process, such as one running as root

Being in the directory's group isn't enough. If Ryan creates `/srv/shared/report.txt`, Nicole shouldn't be able to delete it, even though she can write to the directory. `/tmp` is the everyday example.

### 9. Testing the sticky bit

Ryan creates a file in a root-owned shared directory, and Nicole tries to delete it with the sticky bit on, then off:

```bash
sudo mkdir /srv/stickytest
sudo chmod 1777 /srv/stickytest
sudo -u ryan touch /srv/stickytest/report.txt
sudo -u nicole rm -f /srv/stickytest/report.txt    # sticky bit on
sudo chmod -t /srv/stickytest
sudo -u nicole rm -f /srv/stickytest/report.txt    # sticky bit off
```

The whole run printed one error:

```text
rm: cannot remove '/srv/stickytest/report.txt': Operation not permitted
```

| Sticky bit | Nicole deletes Ryan's file |
|---|---|
| On (`1777`) | Refused |
| Off (`0777`) | Worked. `rm` printed no error |

Nicole could write to the directory both times. Only the sticky bit changed, so the sticky bit is what stopped her.

> **`chmod` detail:** on a directory, GNU `chmod` keeps an existing SetGID bit when given an ordinary numeric mode. Running `chmod 1777` on a directory that was `2770` gives `drwxrwsrwt`, not `drwxrwxrwt`. Use `chmod g-s` to clear it, and check with `ls -ld`.

## The three bits compared

| | SetUID | SetGID | Sticky bit |
|---|---|---|---|
| Value | 4 | 2 | 1 |
| Symbol | `s` (owner) | `s` (group) | `t` (others) |
| On a program | Runs with the owner's effective UID | Runs with the group's effective GID | Not used here |
| On a directory | Ignored on Linux | New entries take the directory's group | Restricts deleting and renaming |
| Example | `chmod 4755` | `chmod 2755` | `chmod 1777` |

## What the modes mean

| Mode | Symbolic | Who can launch it | Runs as |
|---|---|---|---|
| `4700` | `-rws------` | Owner only | Owner |
| `4705` | `-rws---r-x` | Owner and others, but **not** the owning group | Owner |
| `4710` | `-rws--x---` | Owner and the owning group | Owner |
| `4755` | `-rwsr-xr-x` | Everyone | Owner |
| `2750` | `-rwxr-s---` | Owner and the owning group | Whoever launched it, with the program's group |
| `0755` | `-rwxr-xr-x` | Everyone | Whoever launched it |

`4705` is the odd one. Linux picks **one** class per user: owner, then group, then others. A member of the owning group gets the group bits (`---`) and is refused. It doesn't fall through to "others".

I tested `4700`, `4705`, `4755`, `2750` and `0755`. The `4710` row comes from the rules above, and its test is in the open items.

## The SetUID bit vs the `setuid()` call

They share a name but are different things. The bit is a file permission. `setuid()` and `seteuid()` are calls a running program makes.

- `seteuid(uid)` changes only the effective UID, so the process can switch back through the saved UID.
- `setuid(uid)` changes all three UIDs **only when the process is privileged** (normally root). In a program owned by Ryan, it leaves the saved UID as Ryan, so the drop isn't permanent.
- `setresuid(uid, uid, uid)` sets all three explicitly. That's why the [companion program](04-setuid/) uses it.

## Security notes

- Never let untrusted users write to a SetUID program.
- Check the mode again after `chown`. It can clear SetUID and SetGID.
- Opening a directory to a group lets every member read it directly, without the program. After Experiment 5, `chemistry` no longer needs `ls_private` at all.
- Use the least-privileged owner that can do the job, not root by default.
- The `nosuid` mount option makes the kernel ignore the bit.
- Linux ignores SetUID on scripts, so `ls_private.sh` can't replace the compiled program.
- A program that starts hasn't necessarily worked. Check the effective UID and the errors.

## Commands for checking

```bash
ls -ld /srv/setuid /srv/setuid/private
ls -l /srv/setuid/ls_private
id ryan
id brenda
id nicole
id valentine
getent group chemistry
namei -l /srv/setuid/private                          # permissions on every part of the path
findmnt -T /srv/setuid/ls_private -o TARGET,OPTIONS   # look for nosuid
```

## Takeaways

- SetUID means "run as the owner", not "run as root".
- SetGID means "run with the program's group". The user stays the same.
- Three separate questions: may this user launch it, which identity does it get, and does the target allow that identity?
- A test that passes can still prove nothing. Nicole's run worked, but it would have worked without SetGID. Changing one thing at a time, as a user outside the group, is what settled it.
- When SetGID seems to do nothing, check *which* group the program has and what the target allows that group.
- For a shared folder, SetGID sets the group and `umask` decides whether that group can write. You need both.
- The sticky bit protects files from other people who can write to the same directory.
- `chown` can switch SetUID off without any warning.
- Prove a UID with `id` instead of assuming whose it is.

## Open items

- [ ] Create a **subdirectory** inside a `2770` directory and check with `ls -ld` that it gets both the group and the SetGID bit.
- [ ] Run `id brenda` and check whether she is in the `ryan` group. Predict what mode `4710` does when she runs the program, then set it and test.
