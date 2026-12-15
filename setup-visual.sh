#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ "$(id -u)" = 0 ]; then echo 'Run this setup as your normal user, not with sudo.' >&2; exit 1; fi
if ! command -v chromium >/dev/null 2>&1 && ! command -v chromium-browser >/dev/null 2>&1 && ! command -v google-chrome >/dev/null 2>&1; then
  echo 'Install Chromium first (Debian: sudo apt install chromium python3-venv).' >&2; exit 1
fi
python3 -m venv .venv
.venv/bin/python -m pip install --disable-pip-version-check 'playwright>=1.50,<2' 'Pillow>=10,<13'
echo 'Visual browser dependencies installed. Run: sh run.sh'
