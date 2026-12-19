# Security Policy

## Supported versions

SimpleGo Tradecraft is pre-release software (0.1.0-alpha). Only the latest commit on `main` is supported.

## Reporting a vulnerability

Please report vulnerabilities **privately** through GitHub Private Vulnerability Reporting: https://github.com/IT-and-MORE-Systems/simplego-app-tradecraft/security/advisories/new

Never open a public issue for a security problem.

- We acknowledge a report within 72 hours.
- You get a status update within 7 days.
- We follow coordinated disclosure: please give us time to fix before you publish.

## What to include

- The affected file, function or screen
- Steps to reproduce, or a proof of concept
- The impact you expect
- Your name or handle if you want to be credited

## Scope

In scope:

- the core parsers in `core/`: the UTF-8 reader and writer, the hex decoder, the tap code decoder, the Morse key classifier, and the text checks in front of the encoders (a text, a list of received characters or a stream of key presses that makes them read or write out of bounds, hang, or accept what they should refuse)
- the generated tables (`core/src/tc_tables.c`, `core/src/tc_texts.c`) and the scripts that make them, including any way a table entry could differ from its data file without `tools/gen_tables.py --check` noticing
- the build scripts and tools in this repository (`CMakeLists.txt`, `tools/`, the CI workflow)
- the LVGL screens in `ui/` where they pass user input to the core

Out of scope: the SimpleGo host that will run this App and its services (report those in the firmware repository), and vulnerabilities in third-party components (LVGL: report upstream).

No network code exists in this repository. The App has no network, no storage and no account, so there is no remote attack surface in this version.

A wrong table entry, a wrong translation or a wrong signal meaning is not a security vulnerability: please report it as described in [CONTRIBUTING.md](CONTRIBUTING.md) ("Corrections of a table or a translation"). Tradecraft is a reference. It is not an emergency call and makes no promise that anyone sees or understands a signal.
