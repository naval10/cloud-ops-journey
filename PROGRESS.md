# Progress Log

Newest entries at the top. One entry per meaningful step: what I did, what broke, what I learned.

---

## 2026-12-29 · Lab 04 extended to SetGID and the sticky bit

- Ran the program with SetGID (`2750`, group `chemistry`): Nicole could launch it, but `private/` refused her until its group and mode allowed `chemistry`.
- That test wasn't conclusive, because Nicole is already in `chemistry`. Repeated it as a user outside the group: the files were listed with SetGID on and refused with it off.
- The repeat failed at first because the program and directory still belonged to the group `ryan`. `stat` showed the cause.
- Tested the sticky bit: Nicole couldn't delete Ryan's file from a `1777` directory, and could once the bit was removed.
- Tested SetGID on a directory: a new file took the group `chemistry` with the bit on, and Nicole's own group with it off.
- Found that SetGID alone isn't enough for teamwork: Ryan could edit Nicole's file once it was created with `umask 0002` instead of `0022`.
- Write-up: [Linux special permissions](phase-0-fundamentals/labs/04-setuid-ownership-and-execute-permission.md).
- **Next:** check that new subdirectories inherit SetGID, and test mode `4710` with Brenda.

## 2026-12-28 · SetUID ownership and permissions lab

- Showed that SetUID doesn't need root: a program owned by Ryan ran with Ryan's UID (1004) when Brenda launched it, confirmed with `id ryan`.
- Saw `chown` silently clear the SetUID bit, and tested modes `4755`, `4700` and `4705` to separate permission to launch from the identity after launch.
- Found a security problem in the starting state: a root-owned SetUID program that Ryan's group could write to.
- Write-up: [Linux special permissions](phase-0-fundamentals/labs/04-setuid-ownership-and-execute-permission.md).
- **Next:** check Brenda's groups, predict what mode `4710` does for her, then test it.

## 2026-12-22 · setuid lab

- Wrote a minimal setuid C program that lets one user list another user's private directory, and nothing else.
- Fixed two flaws in the first draft: the private directory had been loosened to `751` (which let files be read directly), and privileges were dropped too late with a reversible `seteuid`.
- Compared setuid with ACLs, `sudo` rules and shared groups.
- Write-up: [Delegating access with a setuid binary](phase-0-fundamentals/labs/04-setuid/).
- **Next:** run it on my own VM and paste the output.

## 2026-12-22 · Group-based access control lab

- Built a shared `/srv/chemistry` directory with three user roles: group admin, member and outsider.
- Tested permanent membership against temporary access with a group password and `newgrp`.
- Found the collaboration gap: members couldn't edit each other's files. Fix is setgid + `umask 002`, with the sticky bit to stop cross-deletes.
- Write-up: [Shared directory with group-based access control](phase-0-fundamentals/labs/03-group-based-access-control.md).
- **Next:** run the Part 2 tests and paste the output; redo outsider access with ACLs.

## 2026-12-12 · Lab rebuilt, 200x network slowdown solved

- Rebuilt the home lab from scratch on a new host (Dell Inspiron, 8 GB) with Ubuntu Server 26.04.1.
- Fixed a VirtualBox install rollback (leftover `VBoxUSBMon` service, reboot pending) and turned off Hyper-V with `bcdedit`.
- Traced a VM network running ~200x slower than the host to IPv6 router advertisements resetting the bridged Wi-Fi interface every 3 seconds. Switched to NAT and forwarded host port 2222 to SSH.
- Snapshot taken. Write-up: [Rebuilding the lab VM and a 200x network slowdown](phase-0-fundamentals/labs/02-vm-rebuild-network-troubleshooting.md).
- **Open:** SSH hardening on the new VM (disable password auth, no root login, ufw allowing only SSH).

## 2026-12-11 · Repo created

- Set up this repo to track the path into cloud operations.
- Published the first write-up: [Ubuntu VM and SSH key authentication](phase-0-fundamentals/labs/01-ubuntu-vm-ssh-keys.md).
- **Next:** Phase 0 week 1, Linux basics (Linux Upskill Challenge + OverTheWire Bandit) on the lab VM.

## 2026-12-09 · Home lab up, SSH key auth working

- Built an Ubuntu Server VM in VirtualBox with bridged networking.
- Got SSH key authentication working from Windows after tracking down four separate causes with `ssh -v`.
- Took a snapshot of the working VM, excluded the VM folder from Windows Defender, cleaned up a stray key pair.
- **Open:** server hardening (disable password auth, confirm no root login, ufw allowing only 22) and a DHCP reservation for the VM.
