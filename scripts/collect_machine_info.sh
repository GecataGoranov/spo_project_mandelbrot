#!/usr/bin/env bash

set -euo pipefail

have_command() {
    command -v "$1" >/dev/null 2>&1
}

printf 'Collected at: '
if date --iso-8601=seconds >/dev/null 2>&1; then
    date --iso-8601=seconds
else
    date
fi

printf '\n=== uname ===\n'
if have_command uname; then
    uname -srmo 2>/dev/null || uname -a
else
    printf 'uname is not available\n'
fi

printf '\n=== lscpu ===\n'
if have_command lscpu; then
    lscpu
elif have_command wmic; then
    wmic cpu get Name,NumberOfCores,NumberOfLogicalProcessors /format:list
elif have_command powershell.exe; then
    powershell.exe -NoProfile -Command \
        "Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors | Format-List"
else
    printf 'CPU details are not available on this shell\n'
fi

printf '\n=== memory ===\n'
if have_command free; then
    free -h
elif have_command systeminfo; then
    systeminfo | grep -E 'Total Physical Memory|Available Physical Memory|Virtual Memory' || true
elif have_command powershell.exe; then
    powershell.exe -NoProfile -Command \
        "Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory | Format-List"
else
    printf 'Memory details are not available on this shell\n'
fi

printf '\n=== compiler ===\n'
if have_command g++; then
    g++ --version
elif have_command clang++; then
    clang++ --version
else
    printf 'C++ compiler version is not available\n'
fi
