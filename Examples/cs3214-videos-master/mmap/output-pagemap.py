#!/usr/bin/python3

import sys, struct

pid = int(sys.argv[1])
print (f"pid {pid}")

PGSIZE=4096

with open(f"/proc/{pid}/maps", "r") as mfile:
    with open(f"/proc/{pid}/pagemap", "rb") as pfile:
        for line in mfile:
            L = line.split()
            frm, to = map(lambda x : int(x, 16), L[0].split("-"))
            print (hex(frm), hex(to), L[-1], end=' ')
            fvpn, tvpn = frm, to
            for addr in range(fvpn, tvpn, 0x1000):
                pfile.seek(addr//PGSIZE*8)
                b = pfile.read(8)
                if len(b) == 8:
                    v = struct.unpack('<Q', b)[0]
                    if v & (1<<63) != 0:
                        print ('x', end='')
                    else:
                        print ('.', end='')
            print ()

