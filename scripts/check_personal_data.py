#!/usr/bin/env python3
"""Checks files and Git metadata for personal data before it becomes public.

Called by pre-commit (locally) and by CI (GitHub Actions).

Usage:
  check_personal_data.py FILE ...    check file contents (also commit messages)
  check_personal_data.py --author    git user.email must be a noreply address
  check_personal_data.py --history   check authors, committers and messages of all commits

What is checked:
  1. Generic patterns: email addresses (except noreply/example), MAC addresses
     (e.g. of your own BLE tags), private IPv4 addresses (home network).
  2. A LOCAL denylist with your own terms (name, address, Wi-Fi name …).
     It deliberately lives outside the repo because it contains the data itself:
       default:    ~/.config/stopwatchos/denylist.txt
       other path: environment variable STOPWATCHOS_DENYLIST

To allow a single false positive, put the comment `allow-personal-data` on the same line.

Findings are only printed truncated, so they do not become public via CI logs.

Standard library only, so the script runs anywhere without installation.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

ALLOW_MARKER = "allow-personal-data"
MAX_FILE_BYTES = 1_000_000  # skip larger files (binary data, logs)

EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}")
# Allowed addresses: GitHub noreply, bots, example domains (RFC 2606)
EMAIL_ALLOWED_RE = re.compile(
    r"(@users\.noreply\.github\.com|^noreply@github\.com|^noreply@anthropic\.com"
    r"|@example\.(com|org|net))$",
    re.IGNORECASE,
)

MAC_RE = re.compile(r"\b(?:[0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}\b")
MAC_PLACEHOLDERS = {"00:00:00:00:00:00", "FF:FF:FF:FF:FF:FF", "AA:BB:CC:DD:EE:FF"}

PRIVATE_IP_RE = re.compile(
    r"\b(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}\b"
)


def redact(value: str) -> str:
    """Shows just enough of a finding to locate it."""
    return value[:3] + "..." if len(value) > 3 else "..."


def load_denylist() -> list[str]:
    path = Path(
        os.environ.get("STOPWATCHOS_DENYLIST", Path.home() / ".config/stopwatchos/denylist.txt")
    )
    if not path.is_file():
        if not os.environ.get("CI"):
            print(f"Note: no denylist at {path} – only generic patterns are active.",
                  file=sys.stderr)
        return []
    terms = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line and not line.startswith("#"):
            terms.append(line.lower())
    return terms


def check_line(line: str, denylist: list[str]) -> list[str]:
    """Returns a list of finding descriptions for one line of text."""
    if ALLOW_MARKER in line:
        return []
    findings = []
    for m in EMAIL_RE.finditer(line):
        if not EMAIL_ALLOWED_RE.search(m.group()):
            findings.append(f"email address ({redact(m.group())})")
    for m in MAC_RE.finditer(line):
        if m.group().upper().replace("-", ":") not in MAC_PLACEHOLDERS:
            findings.append(f"MAC address ({redact(m.group())})")
    for m in PRIVATE_IP_RE.finditer(line):
        findings.append(f"private IP address ({redact(m.group())})")
    lower = line.lower()
    for i, term in enumerate(denylist, start=1):
        if term in lower:
            findings.append(f"denylist entry no. {i}")
    return findings


def check_files(paths: list[str], denylist: list[str]) -> int:
    problems = 0
    for name in paths:
        path = Path(name)
        try:
            if path.stat().st_size > MAX_FILE_BYTES:
                continue
            data = path.read_bytes()
        except OSError:
            continue  # deleted file or similar
        if b"\0" in data[:8192]:
            continue  # binary file
        is_commit_msg = path.name in ("COMMIT_EDITMSG", "MERGE_MSG")
        for no, line in enumerate(data.decode("utf-8", errors="replace").splitlines(), 1):
            if is_commit_msg and line.startswith("#"):
                continue  # comment lines inserted by Git
            for f in check_line(line, denylist):
                print(f"{name}:{no}: {f}")
                problems += 1
    return problems


def git(*args: str) -> str:
    return subprocess.run(["git", *args], capture_output=True, text=True,
                          encoding="utf-8", check=True).stdout


def check_author(denylist: list[str]) -> int:
    email = git("config", "user.email").strip()
    name = git("config", "user.name").strip()
    problems = 0
    if not EMAIL_ALLOWED_RE.search(email):
        print("git user.email is not a noreply address – it would be published with every commit.")
        print("  Fix: git config user.email <ID>+<user>@users.noreply.github.com")
        problems += 1
    if any(term in name.lower() for term in denylist):
        print("git user.name contains a denylist entry.")
        problems += 1
    return problems


def check_history(denylist: list[str]) -> int:
    problems = 0
    # %x1f/%x1e as separators so multi-line messages stay cleanly separated
    log = git("log", "--all", "--format=%h%x1f%ae%x1f%ce%x1f%B%x1e")
    for record in filter(None, (r.strip() for r in log.split("\x1e"))):
        sha, author, committer, message = record.split("\x1f", 3)
        for role, email in (("author", author), ("committer", committer)):
            if not EMAIL_ALLOWED_RE.search(email):
                print(f"commit {sha}: {role} email is not a noreply address ({redact(email)})")
                problems += 1
        for line in message.splitlines():
            for f in check_line(line, denylist):
                print(f"commit {sha} (message): {f}")
                problems += 1
    return problems


def main(argv: list[str]) -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    denylist = load_denylist()
    if argv[:1] == ["--author"]:
        problems = check_author(denylist)
    elif argv[:1] == ["--history"]:
        problems = check_history(denylist)
    else:
        problems = check_files(argv, denylist)

    if problems:
        print(f"\n{problems} possible finding(s) of personal data. Please check!")
        print(f"False positive? Put `{ALLOW_MARKER}` as a comment on that line.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
