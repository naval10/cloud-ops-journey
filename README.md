# Cloud & DevOps Journey

A hands-on learning log for my move into cloud operations and DevOps. Everything here is built and broken on my own lab machines: notes, scripts, troubleshooting write-ups and progress.

## About me

Computer engineering student (graduating summer 2028) with a background in operations leadership, re-entering IT with a focus on running, automating and fixing systems rather than writing application code. This repo is me rebuilding my cloud and DevOps skills properly, from the fundamentals up.

**Target roles:** Cloud Support, NOC, Cloud Operations, Junior DevOps / Cloud Engineer

**Goal:** be employable in cloud operations and DevOps *before* I graduate, not after.

## Background

I studied cloud and DevOps in 2022 and passed the AWS Solutions Architect Associate that year. That coursework covered:

| Area | Tools |
|---|---|
| Cloud | AWS (Solutions Architect Associate, 2022), DevOps on cloud |
| Linux and scripting | Linux, Bash scripting |
| Version control | Git, GitHub |
| CI/CD | Jenkins |
| Code quality | SonarQube |
| Artifact management | Nexus |
| Containers and orchestration | Docker, Kubernetes |
| Configuration management | Ansible |
| Monitoring and observability | Prometheus, Grafana |

The roadmap below builds on that: the same DevOps practices (automation, infrastructure as code, CI/CD, monitoring) run through every phase, now on current tooling and documented as I go.

## Roadmap

| Phase | Focus | Timeline | Status |
|---|---|---|---|
| [0. Fundamentals](phase-0-fundamentals/) | Linux, networking, troubleshooting, Bash and Git | Dec 2026 – Jan 2027 | 🟡 In progress |
| [1. AWS SAA](phase-1-aws-saa/) | Solutions Architect Associate retake, hands-on labs | Jan – Mar 2027 | ⚪ Not started |
| [2. DevOps: Automation & IaC](phase-2-automation-iac/) | Python, Terraform, GitHub Actions CI/CD, Docker refresher, CloudWatch | Spring – Summer 2027 | ⚪ Not started |
| [3. CloudOps](phase-3-cloudops/) | AWS CloudOps Engineer Associate | Fall 2027 – early 2028 | ⚪ Not started |

See [PROGRESS.md](PROGRESS.md) for the running log.

## Write-ups

| # | Lab | Phase | What it covers |
|---|---|---|---|
| 01 | [Ubuntu VM and SSH key authentication](phase-0-fundamentals/labs/01-ubuntu-vm-ssh-keys.md) | 0 | VirtualBox home lab, bridged networking, debugging silent SSH key failures with `ssh -v` |
| 02 | [Rebuilding the lab VM and a 200x network slowdown](phase-0-fundamentals/labs/02-vm-rebuild-network-troubleshooting.md) | 0 | VirtualBox install rollback, Hyper-V conflicts, isolating an IPv6 SLAAC issue on bridged Wi-Fi, NAT + port forwarding |
| 03 | [Shared directory with group-based access control](phase-0-fundamentals/labs/03-group-based-access-control.md) | 0 | Users and groups, `gpasswd`, group passwords and `newgrp`, setgid and sticky bits for real collaboration |
| 04 | [Linux special permissions: SetUID, SetGID and the sticky bit](phase-0-fundamentals/labs/04-setuid-ownership-and-execute-permission.md) | 0 | Changing a program's owner, group and mode step by step, launch permission vs effective identity, `chown` clearing SetUID, SetGID and sticky directories |
| 04 (companion) | [Delegating access with a setuid binary](phase-0-fundamentals/labs/04-setuid/) | 0 | Real vs effective UID, a minimal setuid C program, permanent privilege dropping, ACL and sudo alternatives |

## Portfolio projects (planned)

Each one is a cloud build delivered with DevOps practices: infrastructure as code, CI/CD and monitoring. Each will get its own repository with an architecture diagram and a "what broke and how I fixed it" section.

1. **Static site pipeline:** S3 + CloudFront + Route 53 + HTTPS, deployed by GitHub Actions on every push
2. **Three-tier app with Terraform:** VPC, load balancer, auto scaling group and RDS, reproducible from scratch
3. **Monitoring and alerting:** CloudWatch dashboards, alarms on real thresholds and automated remediation

## Lab environment

- Host: Windows 11, VirtualBox
- Guest: Ubuntu Server 26.04.1 (no GUI), NAT networking with SSH port forwarding, managed over SSH
