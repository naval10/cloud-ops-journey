# Phase 0: Fundamentals

**Timeline:** Dec 2026 – Jan 2027 (4 focused weeks) · **Status:** 🟡 In progress

Support and operations interviews test Linux, networking and troubleshooting far more than cloud architecture, so this phase comes first. Every exercise runs on my own Ubuntu Server VM, not a browser sandbox.

## Goals

| Week | Block | Done when I can |
|---|---|---|
| 1 | Linux basics: files, permissions, processes, package managers | Navigate a server and read logs without searching |
| 2 | Linux admin: systemd, users, logs, SSH hardening | Fix a stopped service and lock down SSH confidently |
| 3 | Networking: TCP/IP, subnets, DNS, DHCP, HTTP, ports, firewalls | Explain what happens when a URL is typed, start to finish |
| 4 | Troubleshooting + Bash: ping, dig, curl, ss, traceroute; scripting and Git | Work through "the site is down" methodically, and write a script that parses a log |

## Resources

- [Linux Upskill Challenge](https://linuxupskillchallenge.org/)
- [OverTheWire: Bandit](https://overthewire.org/wargames/bandit/)
- [Professor Messer Network+](https://www.professormesser.com/network-plus/n10-009/n10-009-video/n10-009-training-course/)
- [Jeremy's IT Lab](https://www.youtube.com/@JeremysITLab)
- [The Missing Semester of Your CS Education](https://missing.csail.mit.edu/)

## Reference

- [Linux command reference](linux-commands.md): commands organised by task, with my own notes

## Labs

| # | Lab |
|---|---|
| 01 | [Ubuntu VM and SSH key authentication](labs/01-ubuntu-vm-ssh-keys.md) |
| 02 | [Rebuilding the lab VM and a 200x network slowdown](labs/02-vm-rebuild-network-troubleshooting.md) |
| 03 | [Shared directory with group-based access control](labs/03-group-based-access-control.md) |
| 04 | [Linux special permissions: SetUID, SetGID and the sticky bit](labs/04-setuid-ownership-and-execute-permission.md) |
| 04 (companion) | [Delegating access with a setuid binary](labs/04-setuid/) |
