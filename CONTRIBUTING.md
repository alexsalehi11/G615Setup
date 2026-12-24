# Contributing to G615Setup

## Reproduce first

Please distinguish a host test from a real boot. Include the exact laptop model, BIOS revision, selected menu and last visible message. Do not change a working boot setup just to file a report.

Open an issue with the smallest example you can share. Leave out usernames, full paths, serial numbers, recovery keys, real logs and private data. For a security issue, use GitHub private vulnerability reporting when available.

## Change and test

1. Start a branch from main. Keep unrelated changes separate.
2. Add a test for the behavior you changed, including a failure case where possible.
3. Run `./Test.ps1 -ZigPath $zig -Edk2Path $edk` and `./tests/Media.Tests.ps1`. See the README for prerequisites.
4. Describe the observable change, your test environment and any untested cases in the pull request. Please leave generated files out of Git.

Keep all target checks and failure paths intact. Never commit firmware dumps, private configuration, signing keys or generated images. No hardware changes are required to contribute.
