from functools import reduce
import sys

LENGTH = int(sys.argv[1])

def sum_up_range(start, end):
    sum = 0
    while start < end:
        sum += start
        start += 1
    return sum

# the parent process does the last slice
print(sum_up_range(0, LENGTH))
