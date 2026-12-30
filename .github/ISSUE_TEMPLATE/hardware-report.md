---
name: Hardware report
about: Report an ESP board, image, or driver issue
title: ""
labels: ""
assignees: ""
---

## Reproduction

Give the smallest example and the command that triggered the issue.
State the expected and observed behavior. Separate host, build, boot, and
peripheral observations. Include the first error.

## Target

- Board, revision, chip, and memory profile
- Backend, SDK, compiler, and host versions
- Source commit, lock digest, and application image digest
- Power source and connected peripherals

## Evidence

Report the last working revision and whether the C comparison behaved
differently. Include only a short, sanitized excerpt. Remove credentials,
device identifiers, account information, and personal paths. Keep private
firmware, dumps, and raw logs off the issue tracker.
