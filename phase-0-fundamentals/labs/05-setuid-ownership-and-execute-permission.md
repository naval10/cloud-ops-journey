# Lab 05: Does SetUID Need a Root-Owned Program?

**Date:** 2026-12-28 · **Phase:** 0 (Fundamentals)

[Lab 04](04-setuid/) built a SetUID program. This lab takes one apart on the command line: change its owner and mode one step at a time, and watch which user ID it runs with.

**Answer:** no, SetUID doesn't need root. A SetUID program runs with its **owner's** effective UID, whoever that owner is. Permission to *launch* the program is a separate check that happens first.

**Covers:** SetUID, SetGID and sticky bits, octal modes, real vs effective vs saved UID, how `chown` affects SetUID, execute permission by class

## Lab layout

```
/srv/setuid/
├── ls_private       compiled C program
├── ls_private.c     source code
├── ls_private.sh    shell script
└── private/         ryan:ryan, drwx------, three text files
```

Only Ryan can list `private/` through the normal mode bits.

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

This version is for observing SetUID, not a model to copy. It drops privileges late, and only temporarily. [Lab 04](04-setuid/) has the safer version with `setresuid()`.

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

So Brenda launched the program, but it ran as Ryan. No root ownership was involved.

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

## What the modes mean

| Mode | Symbolic | Who can launch it | Runs as |
|---|---|---|---|
| `4700` | `-rws------` | Owner only | Owner |
| `4705` | `-rws---r-x` | Owner and others, but **not** the owning group | Owner |
| `4710` | `-rws--x---` | Owner and the owning group | Owner |
| `4755` | `-rwsr-xr-x` | Everyone | Owner |
| `0755` | `-rwxr-xr-x` | Everyone | Whoever launched it |

`4705` is the odd one. Linux picks **one** class per user: owner, then group, then others. A member of the owning group gets the group bits (`---`) and is refused. It doesn't fall through to "others".

I tested `4700`, `4705` and `4755`. The `4710` row comes from the rules above, and its test is in the open items.

## The SetUID bit vs the `setuid()` call

They share a name but are different things. The bit is a file permission. `setuid()` and `seteuid()` are calls a running program makes.

- `seteuid(uid)` changes only the effective UID, so the process can switch back through the saved UID.
- `setuid(uid)` changes all three UIDs **only when the process is privileged** (normally root). In a program owned by Ryan, it leaves the saved UID as Ryan, so the drop isn't permanent.
- `setresuid(uid, uid, uid)` sets all three explicitly. That's why Lab 04 uses it.

## Security notes

- Never let untrusted users write to a SetUID program.
- Check the mode again after `chown`. It can clear SetUID and SetGID.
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
namei -l /srv/setuid/private                          # permissions on every part of the path
findmnt -T /srv/setuid/ls_private -o TARGET,OPTIONS   # look for nosuid
```

## Takeaways

- SetUID means "run as the owner", not "run as root".
- Two separate checks: may this user launch it, and then which identity does it get?
- `chown` can switch SetUID off without any warning.
- Prove a UID with `id` instead of assuming whose it is.

## Open items

- [ ] Run `id brenda` and check whether she is in the `ryan` group. Predict what mode `4710` does when she runs the program, then set it and test.
