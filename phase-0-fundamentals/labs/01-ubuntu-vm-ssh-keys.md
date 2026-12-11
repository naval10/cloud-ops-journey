# Lab 01: Ubuntu VM and SSH Key Authentication

**Date:** 2026-12-09 · **Phase:** 0 (Fundamentals)

Built an Ubuntu Server VM in VirtualBox, configured bridged networking, and set up SSH key authentication from Windows. Key auth failed several separate times; diagnosing it taught more than the setup did.

## What I built

| Item | Value |
|---|---|
| Host OS | Windows 11, 16 GB RAM |
| Hypervisor | VirtualBox |
| Guest OS | Ubuntu Server, no GUI |
| VM resources | 4096 MB RAM, 2 vCPU, 25 GB dynamic disk |
| Networking | Bridged adapter |
| VM IP | `<VM_IP>` (DHCP-assigned on the home LAN, so it can change) |
| Interface | `enp0s3` |
| Remote access | OpenSSH server, port 22, key authentication |
| Client | Windows built-in OpenSSH (no PuTTY) |

**Install notes.** Chose a minimal install and ticked "Install OpenSSH server" during setup, which made remote access work with no extra steps afterward. Hit `watchdog: BUG: soft lockup` warnings during the unattended-upgrades step. The install recovered on its own, but the likely cause was Windows Defender scanning the virtual disk (or Hyper-V holding the virtualization layer). Fix: exclude the VirtualBox VMs folder from Defender.

**Why bridged networking mattered.** The VM got its own DHCP lease on the home network, so Windows and the VM could reach each other directly with no port forwarding. With NAT, the VM would sit behind the host and SSH wouldn't work without extra configuration.

**Running it day to day.** Headless start: no console window, reach it over SSH only. When closing the VirtualBox window, use save state or the shutdown signal, never power off.

## The failure, and how I found it

**Symptom:** SSH kept falling back to a password prompt instead of using the key, with no error explaining why. That silence is the hard part, because it just looks like the key "isn't working."

**The tool that solved it:** `ssh -v`. Verbose output shows which key files the client looked for, which it offered, and what the server said back. Every round was diagnosed by reading that output rather than guessing.

**Four separate causes, found in sequence:**

| # | What was wrong | How it showed up in `ssh -v` |
|---|---|---|
| 1 | Keys generated on the wrong machine. I ran `ssh-keygen` inside an SSH session, so the pair landed on the VM, not Windows | Every `identity file` line read `type -1`, meaning no key found at that path |
| 2 | `authorized_keys` on the VM was empty. The earlier append command created the file but wrote nothing | Server never accepted a key; `cat` on the file confirmed it |
| 3 | Keys moved to the wrong place on Windows. I typed `ssh` without the leading dot, so the move renamed the file to `ssh` instead of moving it into `.ssh` | Files missing from the `.ssh` listing; a stray file named `ssh` in the home folder |
| 4 | Key named `my_keys`, which isn't a name SSH looks for by default | The attempted-keys list showed only the built-in names: `id_rsa`, `id_ecdsa`, `id_ed25519` and so on |

**The fix for the last one** was an SSH client config file at `~/.ssh/config` on Windows:

```
Host <VM_IP>
    IdentityFile ~/.ssh/my_keys
```

**Permissions on the VM:** `700` on `~/.ssh`, `600` on `authorized_keys`. The directory needs the execute bit because on a directory that bit means "can enter," not "can run." SSH silently ignores keys in locations it considers too permissive.

**What a working run looks like:**

`Reading configuration data` → `Applying options for <host>` → `identity file ... type 3` → `Offering public key` → `Server accepts key` → `Authenticated using "publickey"`

**The mistake worth not repeating:** an earlier test appeared to log in without a password, which looked like success. It wasn't. `authorized_keys` was empty the whole time, so key auth had never worked. Verify the actual state of things rather than trusting that a command succeeded.

## Concepts

**Which half of a key pair goes where.** The private key proves identity by signing a challenge; the public key verifies that proof. So the private key stays on the machine initiating the connection and never moves. The public key goes onto the server, into `authorized_keys`, the list of keys allowed to log in as that user. I got this backwards at first, which is the most common misunderstanding in this area.

**Why a private key is never shared.** Anyone holding it can authenticate as you to every system that trusts the matching public key. There's no revocation, no way to detect a copy, and logs can no longer tell two people apart. For a second device, generate a second pair and add its public key alongside the first; `authorized_keys` holds many keys, one per line.

**Servers listen, clients connect.** `sshd` was listening on port 22 from first boot, doing nothing until something connected. Web servers on 443 and databases on 5432 follow the same model. This is why an exposed port with weak credentials is how servers get compromised.

**Octal permissions.** Three groups (owner, group, other), three bits each: read 4, write 2, execute 1, summed per group. `600` = owner reads and writes, nobody else gets anything. `700` adds execute for the owner, which on a directory means the ability to enter it.

**`sudo`, and why root isn't the default login.** You run as an ordinary user and elevate per command. A typo in a destructive command fails harmlessly, and every elevation is logged in `/var/log/auth.log`.

**`apt` vs `apt-get`.** Same package system. `apt` is the friendlier interface for typing by hand; `apt-get` has stable output and is what scripts use. A permission error on a lock file means missing `sudo`, not the wrong command.

**PowerShell is not bash.** `mv`, `ls` and `cp` exist as aliases but behave differently. `Move-Item` takes one source and one destination positionally, and a move to a non-existent directory renames the file instead. Wildcard placement matters: `*name` and `name*` match different things.

**Read the error, not just the failure.** "Permission denied" on a lock file points at `sudo`. "A positional parameter cannot be found" is a syntax complaint, not a missing directory. The exact wording usually names the cause.

## Takeaways

- When something fails with no useful error, turn up the logging (`-v`) and read what each side is doing.
- Each fix can reveal the next problem. Keep going until the verbose output shows the success path end to end.
- Verify state (`cat`, `ls -la`) instead of assuming a command worked.
- SSH only looks for specific default key filenames; anything else needs a client config entry.

## Open items

- [x] Snapshot the VM in its working state
- [x] Exclude the VirtualBox VMs folder from Windows Defender
- [x] Remove the stray key pair generated on the VM by mistake
- [ ] Harden the server: disable password authentication, confirm root login is off, enable `ufw` allowing only port 22
- [ ] Reserve the VM's IP on the router (or set a static address) so the `Host` entry in the client config doesn't break on reboot

> **Firewall note:** allow port 22 *before* enabling `ufw`, and keep an existing SSH session open while changing anything SSH-related. Enabling a default-deny firewall over SSH with no rule for SSH disconnects you instantly.
