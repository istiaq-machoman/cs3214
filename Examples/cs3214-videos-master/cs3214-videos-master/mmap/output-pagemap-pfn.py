#!/usr/bin/python3

# version of output-pagemap that outputs the 
# physical page frame numbers.  You need to be root to run this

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
                    # obtain pfn (root only)
                    pfn = ((1<<55) - 1) & v
                    print (f'{pfn:x}')
            print ()

