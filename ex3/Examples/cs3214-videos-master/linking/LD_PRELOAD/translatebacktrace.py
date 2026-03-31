#!/usr/bin/python3
import sys, re, subprocess

for line in sys.stdin:
    # ./deadlock() [0x40070a]
    m = re.match(r'([^\(]+)\(.*\) \[(\S+)\]', line)
    if m:
        exe, addr = m.group(1), m.group(2)
        rc = subprocess.check_output(['addr2line', '-e', exe, addr]).decode('utf-8').strip()
        print (line.strip(), " -> ", rc)
