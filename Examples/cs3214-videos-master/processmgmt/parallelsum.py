#
# Example program that uses Python's multiprocessing module
# to perform a synthetic benchmark, in this case computing
# the sum of 0 to n-1.
#
# The multiprocessing module is implemented directly on top
# of fork() when Python is used under Unix.
#
# written by G. Back for CS3214 Summer 2020
#
from multiprocessing import Process, Array, cpu_count
from functools import reduce
import sys

LENGTH = int(sys.argv[1])
N_PROC = int(sys.argv[2]) if len(sys.argv) > 2 else cpu_count()

# sum up start to end-1 and write the sum to output[pos]
def sum_up_range(start, end, output, pos):
    s = 0
    while start < end:
        s += start
        start += 1

    output[pos] = s

# create shared memory for N_PROC 64-bit long integers
partialSums = Array('l', range(N_PROC))

CHUNK_SIZE = LENGTH//N_PROC
print(f"Chunk size is {CHUNK_SIZE}, using {N_PROC} processes")
assert LENGTH % N_PROC == 0

# spawn N_PROC - 1 children for slice 0 to N_PROC-2
children = []
for i in range(N_PROC-1):
    p = Process(target=sum_up_range, args=(i * CHUNK_SIZE, (i+1) * CHUNK_SIZE, partialSums, i))
    p.start()
    children.append(p)

# the parent process does the last slice
sum_up_range((N_PROC-1) * CHUNK_SIZE, N_PROC * CHUNK_SIZE, partialSums, N_PROC-1)

# wait for children
for p in children:
    p.join()

# sum up the partial sums and print the answer
print(sum(partialSums))
