# Progress Log

Newest entries at the top. One entry per meaningful step: what I did, what broke, what I learned.

---

## 2026-12-11 · Repo created

- Set up this repo to track the path into cloud operations.
- Published the first write-up: [Ubuntu VM and SSH key authentication](phase-0-fundamentals/labs/01-ubuntu-vm-ssh-keys.md).
- **Next:** Phase 0 week 1, Linux basics (Linux Upskill Challenge + OverTheWire Bandit) on the lab VM.

## 2026-12-09 · Home lab up, SSH key auth working

- Built an Ubuntu Server VM in VirtualBox with bridged networking.
- Got SSH key authentication working from Windows after tracking down four separate causes with `ssh -v`.
- Took a snapshot of the working VM, excluded the VM folder from Windows Defender, cleaned up a stray key pair.
- **Open:** server hardening (disable password auth, confirm no root login, ufw allowing only 22) and a DHCP reservation for the VM.
