# Cloud Ops Journey

A hands-on learning log for my move into cloud operations. Everything here is built and broken on my own lab machines: notes, scripts, troubleshooting write-ups and progress.

## About me

Computer engineering student (graduating summer 2028) with a background in operations leadership, re-entering IT with a focus on running and fixing systems rather than writing application code. I previously passed the AWS Solutions Architect Associate (2022) and covered Docker, Ansible, Prometheus and Grafana in earlier coursework. This repo is me rebuilding those skills properly, from the fundamentals up.

**Target roles:** Cloud Support, NOC, Cloud Operations

**Goal:** be employable in cloud operations *before* I graduate, not after.

## Roadmap

| Phase | Focus | Timeline | Status |
|---|---|---|---|
| [0. Fundamentals](phase-0-fundamentals/) | Linux, networking, troubleshooting, Bash and Git | Dec 2026 – Jan 2027 | 🟡 In progress |
| [1. AWS SAA](phase-1-aws-saa/) | Solutions Architect Associate retake, hands-on labs | Jan – Mar 2027 | ⚪ Not started |
| [2. Automation & IaC](phase-2-automation-iac/) | Python, Terraform, GitHub Actions, CloudWatch | Spring – Summer 2027 | ⚪ Not started |
| [3. CloudOps](phase-3-cloudops/) | AWS CloudOps Engineer Associate | Fall 2027 – early 2028 | ⚪ Not started |

See [PROGRESS.md](PROGRESS.md) for the running log.

## Write-ups

| # | Lab | Phase | What it covers |
|---|---|---|---|
| 01 | [Ubuntu VM and SSH key authentication](phase-0-fundamentals/labs/01-ubuntu-vm-ssh-keys.md) | 0 | VirtualBox home lab, bridged networking, debugging silent SSH key failures with `ssh -v` |

## Portfolio projects (planned)

Each of these will get its own repository with an architecture diagram and a "what broke and how I fixed it" section.

1. **Static site pipeline:** S3 + CloudFront + Route 53 + HTTPS, deployed by GitHub Actions on every push
2. **Three-tier app with Terraform:** VPC, load balancer, auto scaling group and RDS, reproducible from scratch
3. **Monitoring and alerting:** CloudWatch dashboards, alarms on real thresholds and automated remediation

## Lab environment

- Host: Windows 11, VirtualBox
- Guest: Ubuntu Server (no GUI), bridged networking, managed over SSH
