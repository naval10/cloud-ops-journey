# Linux Command Reference

Working notes from learning Linux server administration. Organised by what you're
trying to do, not alphabetically — because that's how you look things up when
something is broken.

Commands marked **⚠️** can destroy things. Read twice before running.

---

## Finding your way around

| Command | What it does |
| --- | --- |
| `pwd` | Print working directory — where am I? |
| `ls` | List files |
| `ls -l` | Long format: permissions, owner, size, date |
| `ls -a` | Include hidden files (anything starting with `.`) |
| `ls -lh` | Long format with human-readable sizes |
| `ls -lt` | Sort by modification time, newest first |
| `cd <dir>` | Change directory |
| `cd` | Go home |
| `cd ..` | Up one level |
| `cd -` | Back to the previous directory |
| `tree -L 1 /` | Show the directory tree, one level deep |

**Tab completion** — type a few letters and press Tab. Use it constantly.
**Up arrow** — recall previous commands.

---

## Reading files

| Command | What it does |
| --- | --- |
| `cat <file>` | Dump the whole file to screen |
| `less <file>` | Page through a file (`/` search, `n` next, `q` quit) |
| `head <file>` | First 10 lines |
| `tail <file>` | Last 10 lines |
| `tail -f <file>` | Follow a file as it grows — essential for watching logs |
| `wc -l <file>` | Count lines |

---

## Working with files and directories

| Command | What it does |
| --- | --- |
| `touch <file>` | Create an empty file, or update its timestamp |
| `mkdir <dir>` | Make a directory |
| `mkdir -p a/b/c` | Make nested directories |
| `cp <src> <dst>` | Copy |
| `cp -r <src> <dst>` | Copy a directory and its contents |
| `mv <src> <dst>` | Move or rename |
| ⚠️ `rm <file>` | Delete a file. No undo, no trash |
| ⚠️ `rm -r <dir>` | Delete a directory and everything in it |
| `ln -s <target> <name>` | Create a symbolic link |

**Gotcha:** moving to a destination that doesn't exist *renames* instead.
`mv keys ssh` creates a file called `ssh` if there's no `ssh` directory.

---

## Inodes, hard links and symlinks

Three layers hold a file together:

1. **Blocks** on disk hold the actual data
2. **The inode** holds the metadata — permissions, owner, timestamps, size, link
   count — and points to the blocks. It does *not* hold the filename
3. **The directory** is a table mapping filenames to inode numbers

So a filename is just a pointer, stored in a directory, to an inode.

| Command | What it does |
| --- | --- |
| `ls -i` | Show inode numbers |
| `stat <file>` | Inode, link count, timestamps, block usage |
| `ln <target> <name>` | Hard link — a second directory entry for the same inode |
| `ln -s <target> <name>` | Symlink — a small file containing a path |
| `df -i` | Inode usage per filesystem |
| `find <dir> -inum <n>` | Find every name pointing at an inode |

### `stat`: everything the inode knows about a file

| Command | What it does |
| --- | --- |
| `stat <file>` | Full metadata: size, blocks, inode, links, permissions, owner, timestamps |
| `stat -c '%a %U:%G %n' <file>` | Just octal permissions, owner:group and name, e.g. `600 val:val authorized_keys` |
| `stat -c '%y' <file>` | Last modified time only |
| `stat -L <symlink>` | Follow a symlink and show the target's metadata |
| `stat -f <path>` | Filesystem info (type, free blocks, free inodes) instead of the file |

**The three timestamps:**

- **Access** (atime): last time the contents were read
- **Modify** (mtime): last time the contents changed
- **Change** (ctime): last time the *inode* changed, such as permissions, owner or link count. Not creation time
- **Birth**: creation time, shown only where the filesystem records it

**Where `stat` solves a ticket.** SSH ignores a key and you suspect permissions:
`stat -c '%a %U' ~/.ssh ~/.ssh/authorized_keys` answers it in one line (want
`700` and `600`, owned by you). Easier to read than `ls -l`, and it gives the
octal number directly.

### Hard links

A second directory entry pointing at the same inode number. There is **no
"original"** — both names are equal, and neither is primary.

The inode keeps a **link count** of how many names point to it. Removing a name
decrements it; the data is freed only when it reaches zero. That's why the system
call is `unlink`, not `delete`.

So deleting one name leaves the data intact and reachable through the other.

**Can't cross filesystems**, because inode numbers are assigned per filesystem —
a directory entry on one can't reference an inode on another.

### Symlinks

A file in its own right, with its own inode, whose contents are a path string.

Because it stores a path rather than an inode number, it **breaks** if the target
is moved or deleted — a dangling link. For the same reason it **can** cross
filesystems.

### Two things this explains

**"I deleted the log file but the disk is still full."** A process holding the
file open keeps the data alive even after the link count hits zero — the inode
isn't released until the file handle closes. Restart the service writing to it,
or truncate the file instead of deleting it.

**A filesystem can run out of inodes while showing free space.** Millions of tiny
files exhaust the inode table before they exhaust the blocks. `df -h` looks fine,
writes fail anyway. Check with `df -i`.

**Reading `ls -l`:** the second column is the link count. Directories start at 2 —
one for the name in the parent, one for `.` inside. Each subdirectory adds another
because of its `..`.

---

## Permissions

Three groups — owner, group, other. Three bits each:

| Bit | Value | On a file | On a directory |
| --- | --- | --- | --- |
| read | 4 | view contents | list contents |
| write | 2 | modify | create/delete inside |
| execute | 1 | run it | **enter it** |

Add the values per group. Common ones:

| Mode | Meaning | Typical use |
| --- | --- | --- |
| `600` | owner read+write, nobody else | `~/.ssh/authorized_keys`, private keys |
| `700` | owner everything, nobody else | `~/.ssh` and other private directories |
| `644` | owner read+write, everyone reads | ordinary files |
| `755` | owner everything, others read+enter | ordinary directories, scripts |

| Command | What it does |
| --- | --- |
| `chmod 600 <file>` | Set permissions by octal value |
| `chmod +x <file>` | Make executable |
| `chown user:group <file>` | Change owner and group |
| `ls -l` | Read current permissions |

**Note:** execute on a *directory* means "can enter," not "can run." A directory
without execute is unusable even if readable.

---

## Users and privilege

| Command | What it does |
| --- | --- |
| `whoami` | Current user |
| `groups` | Groups you belong to |
| `id` | User and group IDs |
| `sudo <command>` | Run one command as root |
| `sudo -i` | Interactive root shell |
| `su - <user>` | Switch to another user |
| `sudo visudo` | Edit the sudoers file safely (validates before saving) |
| `adduser <name>` | Create a user |
| `usermod -aG <group> <user>` | Add a user to a group |

**Never** edit `/etc/sudoers` directly — a syntax error locks everyone out of sudo.

Elevation is logged in `/var/log/auth.log`.

### Looking up accounts

| Command | What it does |
| --- | --- |
| `getent passwd` | All accounts, local **and** from any directory service |
| `getent passwd <user>` | One account's record |
| `getent group <group>` | One group's record and members |
| `getent hosts <name>` | Name resolution via NSS, not just DNS |
| `chage -l <user>` | Password aging: expiry, last change, warning period |
| `sudo chage -M 90 <user>` | Force a password change every 90 days |
| `sudo chage -E 2027-06-30 <user>` | Set an account expiry date |
| `finger <user>` | Name, home, shell, last login (legacy, rarely installed) |

**Why `getent` and not `cat /etc/passwd`.** The file only holds *local* accounts.
`getent` queries the Name Service Switch, so on a server joined to LDAP or Active
Directory it returns directory accounts too. On such a machine, grepping
`/etc/passwd` for a real user finds nothing and looks like the account doesn't
exist.

**Where `chage` solves a ticket.** Someone can't log in, the password is correct,
and the account isn't locked. `chage -l` shows the password expired or the account
hit a hard expiry date — neither of which shows up in `/etc/passwd` or in any
error message the user sees.

---

## Packages (Debian/Ubuntu)

| Command | What it does |
| --- | --- |
| `sudo apt update` | Refresh the package lists |
| `sudo apt upgrade` | Install available upgrades |
| `sudo apt install <pkg>` | Install |
| `sudo apt remove <pkg>` | Remove, keeping config |
| `sudo apt purge <pkg>` | Remove including config |
| `sudo apt autoremove` | Clean up orphaned dependencies |
| `apt search <term>` | Search available packages |
| `apt show <pkg>` | Details about a package |

`apt` is for typing by hand; `apt-get` has stable output and is what scripts use.
Both use the same package system.

Sources live in `/etc/apt/sources.list.d/`.

---

## Processes

| Command | What it does |
| --- | --- |
| `ps aux` | All running processes |
| `ps aux \| grep <name>` | Find a specific process |
| `top` / `htop` | Live process view |
| `kill <pid>` | Ask a process to stop |
| ⚠️ `kill -9 <pid>` | Force kill — no cleanup, last resort |
| `pkill <name>` | Kill by name |
| `jobs` | Background jobs in this shell |
| `Ctrl+C` | Interrupt the running command |
| `Ctrl+Z` | Suspend it |

---

## Services (systemd)

| Command | What it does |
| --- | --- |
| `systemctl status <svc>` | Is it running? Recent log lines |
| `sudo systemctl start <svc>` | Start |
| `sudo systemctl stop <svc>` | Stop |
| `sudo systemctl restart <svc>` | Restart |
| `sudo systemctl reload <svc>` | Reload config without dropping connections |
| `sudo systemctl enable <svc>` | Start at boot |
| `sudo systemctl disable <svc>` | Don't start at boot |
| `systemctl list-units --type=service` | All services |

---

## Logs

| Command | What it does |
| --- | --- |
| `journalctl -u <svc>` | Logs for one service |
| `journalctl -f` | Follow the system log live |
| `journalctl -u <svc> --since "10 min ago"` | Recent logs for a service |
| `tail -f /var/log/syslog` | Follow the general system log |
| `tail -f /var/log/auth.log` | Follow authentication attempts |

**Troubleshooting habit:** when something fails, the log usually names the cause.
Search for `error`, `failed`, `denied` rather than reading top to bottom.

---

## Text processing

| Command | What it does |
| --- | --- |
| `grep <pattern> <file>` | Find lines matching a pattern |
| `grep -i` | Case insensitive |
| `grep -r <pattern> <dir>` | Search recursively |
| `grep -v <pattern>` | Invert — lines that *don't* match |
| `grep -n` | Show line numbers |
| `cut -d: -f1 /etc/passwd` | Extract a field by delimiter |
| `sort` / `sort -u` | Sort / sort and deduplicate |
| `uniq -c` | Count repeated lines (needs sorted input) |
| `awk '{print $1}'` | Print a column |
| `sed 's/old/new/g'` | Find and replace |

**Pipes** chain them: `cat access.log | grep 404 | wc -l` counts 404s.

---

## Finding things

| Command | What it does |
| --- | --- |
| `find <dir> -name "<pattern>"` | Find by filename |
| `find <dir> -type f -mtime -1` | Files modified in the last day |
| `find <dir> -size +100M` | Files over 100MB |
| `which <command>` | Where a command lives |
| `locate <name>` | Fast filename search (needs `updatedb`) |

---

## Disk and memory

| Command | What it does |
| --- | --- |
| `df -h` | Disk space by filesystem |
| `du -sh <dir>` | Size of a directory |
| `du -sh * \| sort -h` | What's taking up space here |
| `free -h` | Memory usage |
| `lsblk` | Block devices and partitions |

---

## Networking

| Command | What it does |
| --- | --- |
| `ip a` | Interfaces and their addresses |
| `ip route` | Routing table — where traffic goes |
| `ping <host>` | Is it reachable? |
| `dig <domain>` | DNS lookup |
| `curl -o <file> <url>` | Download a file |
| `curl -I <url>` | Headers only |
| `ss -tlnp` | Listening ports and what's on them |
| `nmap <host>` | Scan for open ports |
| `traceroute <host>` | Path to a destination |

**The four things every host needs:** IP address, subnet mask, default gateway,
DNS server. `ip a` shows the first two, `ip route` the third, `/etc/resolv.conf`
the fourth.

`ip a` answers "what's my address." `ip route` answers "where do I send traffic
that isn't local." Different questions — when someone has an IP but no internet,
the problem is usually the gateway.

---

## SSH

| Command | What it does |
| --- | --- |
| `ssh <user>@<host>` | Connect |
| `ssh -p <port> <user>@<host>` | Connect on a non-default port |
| `ssh -v <host>` | Verbose — essential for debugging auth |
| `ssh-keygen -t ed25519` | Generate a key pair |
| `ssh-copy-id <user>@<host>` | Copy your public key to a server |
| `scp <file> <user>@<host>:<path>` | Copy a file over SSH |

**Key direction:** private key stays on the machine you connect *from*; public key
goes into `~/.ssh/authorized_keys` on the machine you connect *to*.

**Client config** at `~/.ssh/config` saves typing:

```
Host myserver
    Hostname 127.0.0.1
    Port 2222
    User valentine
```

Then just `ssh myserver`.

**When keys silently fail**, check in this order:
1. Permissions — `700` on `~/.ssh`, `600` on `authorized_keys`
2. Is the key at a name SSH looks for, or named in `IdentityFile`?
3. Is the public key actually *in* `authorized_keys`? Check, don't assume
4. Run `ssh -v` and read which keys were offered and what came back

---

## Archives

| Command | What it does |
| --- | --- |
| `tar -czf out.tar.gz <dir>` | Create a gzipped archive |
| `tar -xzf file.tar.gz` | Extract |
| `tar -tzf file.tar.gz` | List contents without extracting |
| `gzip <file>` / `gunzip <file>` | Compress / decompress a single file |
| `zip -r out.zip <dir>` / `unzip` | Zip format |

---

## Scheduling

| Command | What it does |
| --- | --- |
| `crontab -e` | Edit your scheduled jobs |
| `crontab -l` | List them |
| `systemctl list-timers` | systemd timers |

Cron format: `minute hour day month weekday command`

---

## Getting help

| Command | What it does |
| --- | --- |
| `man <command>` | Full manual. `/` searches, `n` next match, `q` quits |
| `man -k <keyword>` | Search manual descriptions |
| `<command> --help` | Quick usage summary |
| `tldr <command>` | Common examples, no theory |

`tldr` for "how do I do the usual thing." `man` when you need an option that
isn't common — some settings only exist in the manual.

---

## Notes to self

Add your own as you go. Things that bit you are worth writing down.
