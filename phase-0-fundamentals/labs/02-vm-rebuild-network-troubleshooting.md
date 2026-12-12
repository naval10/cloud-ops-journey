# Lab 02: Rebuilding the Lab VM and a 200x Network Slowdown

**Date:** 2026-12-12 · **Phase:** 0 (Fundamentals)

The VM from [Lab 01](01-ubuntu-vm-ssh-keys.md) lived on a machine I no longer have, so I rebuilt the lab from scratch on a different laptop (Dell Inspiron, 8 GB RAM). The rebuild hit four problems in sequence. The third one also explains the soft lockups and hangs from Lab 01.

## Current working setup

| Item | Value |
|---|---|
| Host | Windows 11, Dell Inspiron, 8 GB RAM |
| Hypervisor | VirtualBox (Hyper-V turned off) |
| Guest OS | Ubuntu Server 26.04.1 LTS, no GUI |
| Networking | NAT adapter, host port 2222 forwarded to guest port 22 |
| Remote access | SSH key authentication via a `~/.ssh/config` alias |
| Network speed | ~1.37 MB/s (was 661 B/s) |
| Backup | Snapshot taken of the working VM |

## Problem 1: VirtualBox install failed and rolled back

**Symptom:** the installer ran, then reverted everything. The MSI log was thousands of lines long.

**Found by** searching the log for `Error`, `failed` and `Return value 3` rather than reading it top to bottom:

```
*** Error: Starting service 'VBoxUSBMon' failed: VERR_UNRESOLVED_ERROR (1058 / 0x422)
Service in INF section "DefaultInstall.NTAMD64.Services" already marked for deletion, skipping
```

Windows error 1058 means the service is disabled or can't start. A `VBoxUSBMon` service left over from an earlier install was marked for deletion and wouldn't clear until a reboot. The top of the log confirmed it: `MsiSystemRebootPending = 1`.

**Fix:** restart Windows, then reinstall.

## Problem 2: Hyper-V degrading VirtualBox

With Hyper-V active, VirtualBox can't use hardware virtualization directly and falls back to a slow compatibility mode. On Windows 11, Core Isolation / Memory Integrity turns Hyper-V on by default, and so do Docker Desktop, WSL2 and Windows Sandbox.

**Fix:** in an admin PowerShell, then **reboot** (the change does nothing until Windows restarts):

```powershell
bcdedit /set hypervisorlaunchtype off
```

Set it back to `auto` when WSL2 or Docker Desktop is needed again.

**Check it worked:** VirtualBox's status bar shows a blue **V** with proper hardware virtualization, and a green **turtle** in compatibility mode.

## Problem 3: VM network 200x slower than the host

**Symptom:** `apt` downloading at 661 B/s. Ubuntu installs failing at the security-updates step. The terminal appearing frozen for 30+ minutes.

### How it was isolated

There were three candidate causes: the internet connection, the VM's networking, or the Ubuntu mirror. One test separated all three: download the same 5 MB file on the VM and on Windows, on the same network, minutes apart, from a host unrelated to Ubuntu.

| Where | Average speed | Time |
|---|---|---|
| Windows host | 1.87 MB/s | 2 s |
| VM, bridged adapter | 9.2 KB/s | 9 min 10 s |
| VM, NAT adapter | 1.37 MB/s | 3 s |

Windows fast and VM slow rules out the connection. A non-Ubuntu host rules out the mirror. That leaves the VM's networking.

### The mechanism

Found in `/var/log/installer/subiquity-server-debug.log`, read from the installer shell:

```
DEBUG probert.network:581 event for addr_change: CHANGE {'family': 10, 'local': b'<IPv6_PREFIX>:...'}
DEBUG root:38 start: subiquity/Network/_send_update: CHANGE enp0s3
```

These lines repeated every three seconds. The home router broadcasts IPv6 router advertisements (SLAAC). A bridged adapter puts the VM's interface directly on the LAN, so each advertisement reassigned an address and triggered an interface reload, killing any HTTP transfer in flight. Disabling IPv6 in the installer UI didn't help, because SLAAC kept re-adding it.

Bridging over **Wi-Fi** makes it worse: the VM presents its own MAC address on a wireless network, which access points handle inconsistently.

**Partial fix tried first:** forcing apt to IPv4 with `-o Acquire::ForceIPv4=true` took throughput from 661 B/s to 3 KB/s. That was real but nowhere near enough, which showed the problem was deeper than apt's protocol choice.

**Fix:** VirtualBox Settings → Network → Adapter 1 → Attached to: **NAT**. NAT puts the VM behind the host's network stack, so router advertisements never reach it.

## Problem 4: SSH unreachable under NAT

An expected consequence of the fix. NAT puts the VM on a private network inside VirtualBox (`10.0.2.15`) with no route from Windows.

**Fix:** port forwarding. Settings → Network → Adapter 1 → Advanced → Port Forwarding, host port `2222` → guest port `22`. Windows connects to `127.0.0.1:2222` and VirtualBox hands the connection to the VM.

Client config on Windows, `C:\Users\<user>\.ssh\config`:

```
Host labvm
    Hostname 127.0.0.1
    Port 2222
    User <user>
```

The `Host` value is just a nickname: `ssh labvm` applies everything in the block. With the key at a default name (`id_ed25519`), no `IdentityFile` line is needed.

## Troubleshooting methods that worked

- **Search logs, don't read them.** The MSI log ran to thousands of lines and the answer was two of them. Search for `Error`, `*** Error`, `failed`, `returned actual error code`, `Return value 3`. Everything after the failure is usually rollback noise.
- **Read where in the sequence it broke, not just that it broke.** When the Ubuntu installer failed, the lines above the error showed GRUB, the kernel and openssh-server all installed. Only the optional security-updates step had failed, which is why the system booted normally after a power cycle.
- **Design one test that separates every candidate cause.** Three possible causes, one controlled download, three distinguishable outcomes. Better than changing settings one at a time and hoping.
- **Control the variables.** Same file, same URL, minutes apart, not simultaneously.
- **Read debug logs for the mechanism.** The installer debug log turned "the network is slow" into "router advertisements are resetting the interface every three seconds." A mechanism is what lets you pick the right fix instead of guessing.
- **Measure after every change.** 661 B/s → 3 KB/s → 1.37 MB/s. Each number said whether to stop or keep going.
- **Verify success claims.** A 430-byte "download" turned out to be an HTML redirect page, found by `cat`-ing the file. A command exiting without error is not evidence it did what you wanted.

## What went wrong in the process

- **Changed three things at once** (vCPU count, Hyper-V, IPv6), then couldn't tell which one mattered. One change, one measurement.
- **Reinstalled repeatedly to fix a network problem.** Three Ubuntu installs failed at the same step for the same reason. Reinstalling can't fix a network fault, and the failing step was optional.
- **Didn't snapshot.** Two VMs lost to a step that takes five seconds. The rebuilt VM now has one.

## The interview version

> A VM was running at roughly 1/200th of its host's network speed. I isolated it with controlled downloads against a neutral host, which ruled out the connection and the package mirror. Reading the installer's debug log, I found the router's IPv6 advertisements were resetting the bridged interface every three seconds and killing transfers mid-flight. Switching the adapter to NAT fixed it, and I set up port forwarding to keep SSH access.

## Open items

- [x] Snapshot the rebuilt VM
- [x] Decide on Hyper-V and NAT defaults
- [ ] Harden SSH on the new VM: disable password authentication, confirm root login is off, enable `ufw` allowing only SSH. Allow the port *before* enabling the firewall, and keep a second session open.
