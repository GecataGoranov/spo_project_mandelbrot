#!/usr/bin/env bash

set -euo pipefail

printf 'Collected at: '
date --iso-8601=seconds

printf '\n=== uname ===\n'
uname -srmo

printf '\n=== lscpu ===\n'
lscpu

printf '\n=== memory ===\n'
free -h

printf '\n=== compiler ===\n'
g++ --version

