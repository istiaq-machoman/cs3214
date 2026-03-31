#!/usr/bin/env python3
#
# Simulate the timelines of processes accessing critical sections
# and output svg with timelines
#
# Simulates n processes contending for k locks
#
# TBD: simulate scheduling on limited number of CPUs
#      (currently assumes unlimited number of CPUs)
#
# written by godmar@gmail.com for CS3214 Summer 2020
#
import heapq
import svgwrite
import sys
from numpy import random as npy_random
import random
from collections import defaultdict

SW=20
YSCALE=4

UNLOCK, LOCK = range(2)

RUNNING_LOCKED, RUNNING_UNLOCKED, BLOCKED = range(3)

def mapstatetocolor(state, lock):
    if state == RUNNING_UNLOCKED:
        return 'lightgreen'
    elif state == BLOCKED:
        return 'white'
    elif state == RUNNING_LOCKED:
        return ['red', 'lightblue', 'yellow', 'brown'][lock]
    else:
        raise Exception()

class Process: 
    def __init__(self, id, compute, hold, nlocks):
        self.id = id
        self.locks = range(nlocks)
        self.compute = compute
        self.hold = hold
        self.state = RUNNING_UNLOCKED
        self.lasttime = 0
        self.x = SW/2 + self.id * SW
        self.owns = None

    def __lt__(self, that):
        return self.id < that.id

    def computeTime(self):
        return self.compute

    def holdTime(self):
        return self.hold

    def nextLock(self):
        return random.sample(self.locks, 1)[0]

    def enterNewState(self, dwg, time, newstate, lock = None):
        stroke = mapstatetocolor(self.state, self.owns)
        dwg.add(dwg.line(start = (self.x, self.lasttime * YSCALE), end = (self.x, time * YSCALE), stroke=stroke, stroke_width=SW))
        self.lasttime = time
        self.state = newstate

class PoissonProcess(Process):
    def __init__(self, id, compute, hold, nlock):
        Process.__init__(self, id, compute, hold, nlock)

    def computeTime(self):
        v = npy_random.poisson(self.compute)
        return max(v, 1)

    def holdTime(self):
        v = npy_random.poisson(self.hold)
        return max(v, 1)

def simulate(MAXSIMTIME, procs, svgfilename):

    waitingforlock = defaultdict(list)
    lockholder = defaultdict(lambda : None)

    dwg = svgwrite.Drawing(svgfilename, profile='tiny')
    evqueue = []
    heapq.heapify(evqueue)
    cputime = 0
    nprocs = len(procs)

    def schedule(when, what, lock, process):
        heapq.heappush(evqueue, (when, what, lock, process))

    for i in range(nprocs):
        schedule(procs[i].computeTime(), LOCK, procs[i].nextLock(), procs[i])

    time = 0
    nrunning = nprocs
    while len(evqueue) > 0 and time < MAXSIMTIME:
        lasttime = time
        time, type, lock, proc = heapq.heappop(evqueue)
        delta = time - lasttime
        cputime += delta * nrunning
        #print(f'time {time} {"LOCK" if type == LOCK else "UNLOCK"} {lock} {proc.id}', file=sys.stderr)
        if type == LOCK:
            if lockholder[lock]:
                waitingforlock[lock].append(proc)
                nrunning -= 1
                proc.enterNewState(dwg, time, BLOCKED)
            else:
                lockholder[lock] = proc
                proc.owns = lock
                schedule(time + proc.holdTime(), UNLOCK, lock, proc)
                proc.enterNewState(dwg, time, RUNNING_LOCKED)

        elif type == UNLOCK:
            proc.enterNewState(dwg, time, RUNNING_UNLOCKED, lock)
            proc.owns = None
            if len(waitingforlock[lock]) == 0:
                lockholder[lock] = None
            else:
                nproc = waitingforlock[lock].pop(0) 
                lockholder[lock] = nproc
                nproc.owns = lock
                nproc.enterNewState(dwg, time, RUNNING_LOCKED)
                nrunning += 1
                schedule(time + nproc.holdTime(), UNLOCK, lock, nproc)
            
            schedule(time + proc.computeTime(), LOCK, proc.nextLock(), proc)
        else:
            raise Exception()

    for p in procs:
        p.enterNewState(dwg, time, None, p.owns)

    dwg.save()
    return cputime / (time * nprocs)

#
# example from lecture slide set 7/12/2020
#
random.seed(44)
npy_random.seed(42)

NCPUS=5
T = [([Process(i, 2, 2, 1) for i in range(NCPUS)], 'regular-2-2-1.svg'),
    ([Process(i, 18, 2, 1) for i in range(NCPUS)], 'regular-18-2-1.svg'),
    ([PoissonProcess(i, 2, 2, 1) for i in range(NCPUS)], 'poisson-2-2-1.svg'),
    ([PoissonProcess(i, 18, 2, 1) for i in range(NCPUS)], 'poisson-18-2-1.svg'),
    ([Process(i, 2, 2, 2) for i in range(NCPUS)], 'regular-2-2-2.svg'),
    ([Process(i, 18, 2, 2) for i in range(NCPUS)], 'regular-18-2-2.svg'),
    ([PoissonProcess(i, 2, 2, 2) for i in range(NCPUS)], 'poisson-2-2-2.svg'),
    ([PoissonProcess(i, 18, 2, 2) for i in range(NCPUS)], 'poisson-18-2-2.svg'),
    ([Process(i, 2, 2, 4) for i in range(NCPUS)], 'regular-2-2-4.svg'),
    ([Process(i, 18, 2, 4) for i in range(NCPUS)], 'regular-18-2-4.svg'),
    ([PoissonProcess(i, 2, 2, 4) for i in range(NCPUS)], 'poisson-2-2-4.svg'),
    ([PoissonProcess(i, 18, 2, 4) for i in range(NCPUS)], 'poisson-18-2-4.svg')]

for procs, fname in T:
    cpu = simulate(MAXSIMTIME = 100, procs = procs, svgfilename = fname)
    print (f'{fname} CPU Utilization {cpu}')

