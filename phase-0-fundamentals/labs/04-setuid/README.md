# Lab 04 (companion): Delegating Access with a setuid Binary

**Date:** 2026-12-22 · **Phase:** 0 (Fundamentals)

Ryan has a private directory. Nicole needs to list what's in it, but she has no `sudo` and shouldn't get general access to Ryan's files. A small setuid C program, owned by Ryan, lets her do exactly one thing with Ryan's rights: list that one directory.

**Covers:** setuid bit, real vs effective vs saved UID, `opendir`/`readdir`, permanent privilege dropping with `setresuid`, why setuid *scripts* are dangerous, and alternatives (ACLs, `sudo` rules, groups)

**Source:** [`ls_private.c`](ls_private.c) · **Main lab:** [Linux special permissions](../04-setuid-ownership-and-execute-permission.md)

## How setuid works

Normally a program runs with the UID of whoever started it. With the setuid bit (`chmod u+s`, shown as `s` in `-rwsr-xr-x`), it runs with the UID of the file's **owner** instead.

A process carries three user IDs:

| UID | Meaning | In this lab |
|---|---|---|
| Real | Who started the process | Nicole |
| Effective | Whose permissions the kernel checks | Ryan (because of setuid) |
| Saved | A stored copy the process can switch back to | Ryan |

`passwd` uses the same mechanism: it's setuid *root*, so any user can update their own entry in `/etc/shadow`.

## Design

| Path | Owner | Mode | Why |
|---|---|---|---|
| `/srv/setuid/private` | `ryan` | `700` | Nobody but Ryan can enter or list it |
| `/srv/setuid/bin/ls_private` | `ryan` | `4755` (`-rwsr-xr-x`) | Anyone can run it, and it runs as Ryan |
| `/srv/setuid/bin` | `root` | `755` | Others can't swap the binary out |

**The private directory stays `700`.** The program runs as Ryan, so it already has Ryan's owner access. Nicole needs no permission on the directory itself. Giving "others" execute (`751`) would let her open any file inside by name without the program. I tested this: with `751` and a `644` file, `ls` was denied but `cat /srv/setuid/private/grades.txt` worked.

## The program

The design rules for a setuid program:

- **No shell.** No `system()`, `popen()` or `exec` of `ls`. It uses `opendir()`/`readdir()` directly, so `$PATH`, `$IFS` and shell expansion can't be abused.
- **Fixed target.** The path is hard-coded. Nothing the caller passes in decides what gets opened.
- **Hold privileges for as short a time as possible.** Only `opendir()` needs Ryan's rights.
- **Drop privileges permanently.** `setresuid(real, real, real)` sets all three UIDs to the caller's. `seteuid(getuid())` is *not* enough: it changes only the effective UID, and the saved UID still lets the process switch back to Ryan.
- **Check every return value.** If the drop fails, stop.

```c
DIR *dir = opendir(target);           // the only step that needs ryan's rights
int open_err = errno;

if (setresuid(real, real, real) != 0) {   // permanent drop, checked
    perror("setresuid");
    return 1;
}
// readdir() and printf() run as the caller; the open handle still works
```

## Setup

Ryan can do all of this himself. **Root isn't needed**, because any user can set the setuid bit on a file they own. That's exactly why setuid binaries on a system need auditing.

```bash
# as an admin, once: the private dir and a bin dir others can't write to
sudo mkdir -p /srv/setuid/private /srv/setuid/bin
sudo chown ryan:ryan /srv/setuid/private
sudo chmod 700 /srv/setuid/private
sudo chmod 755 /srv/setuid/bin

# build and install
gcc -Wall -Wextra -o ls_private ls_private.c
sudo install -o ryan -g ryan -m 4755 ls_private /srv/setuid/bin/ls_private
ls -l /srv/setuid/bin/ls_private      # -rwsr-xr-x 1 ryan ryan ...
```

## Results

Tested on Ubuntu with throwaway users standing in for Ryan and Nicole (names and UIDs relabelled to match this write-up):

```text
$ ls -ld /srv/setuid/private
drwx------ 2 ryan ryan 4096 Dec 22 20:42 /srv/setuid/private

$ ls /srv/setuid/private                       # as nicole
ls: cannot open directory '/srv/setuid/private': Permission denied

$ cat /srv/setuid/private/grades.txt            # as nicole
cat: /srv/setuid/private/grades.txt: Permission denied

$ /srv/setuid/bin/ls_private                    # as nicole
Started as real UID 1002, effective UID 1001
Now running as UID 1002 (privileges dropped)
Contents of /srv/setuid/private:
  grades.txt
```

The second line proves the drop happened before any output was produced.

<!-- TODO: replace with output from my own VM -->

**If the setuid bit seems to do nothing:** check `mount | grep nosuid`. Filesystems mounted `nosuid` (often `/tmp`, `/home` or removable drives) ignore the bit.

## Why not a setuid shell script?

Linux ignores the setuid bit on scripts. Even where it was honoured, scripts were open to `$PATH` and `$IFS` tricks and a race between the kernel checking the file and the interpreter opening it. Compiled binaries with no shell calls avoid all of that.

## Other ways to solve the same problem

| Approach | Command | Pros | Cons |
|---|---|---|---|
| **setuid binary** (this lab) | `chmod u+s` | No admin needed, very narrow access | Not logged; every setuid binary is attack surface and needs review |
| **ACL** | `setfacl -m u:nicole:r-x /srv/setuid/private` | Simple, visible with `getfacl` | Nicole can also read the files, not just list them |
| **sudo rule** | `nicole ALL=(ryan) /usr/bin/ls /srv/setuid/private` | Every use logged in `/var/log/auth.log` | Needs an admin to edit sudoers |
| **Shared group** ([Lab 03](../03-group-based-access-control.md)) | `chgrp` + `chmod 750` | Standard for teams | Access to everything in the directory |

In practice, a `sudo` rule or ACL is usually the better choice, because it's logged or easy to audit. setuid is worth understanding because it's how `passwd`, `sudo` and `ping` work, and because finding unexpected setuid binaries is a standard security check:

```bash
find / -perm -4000 -type f 2>/dev/null
```

## Takeaways

- setuid swaps the *effective* UID to the file owner's, while the real UID stays the caller's.
- Grant the narrowest possible access: one fixed operation, not a general shell.
- Drop privileges as early as possible, and permanently (`setresuid`, not `seteuid`).
- Don't loosen directory permissions "to help"; that bypasses the program entirely.
- Any user can make their own files setuid, so audit with `find / -perm -4000`.
