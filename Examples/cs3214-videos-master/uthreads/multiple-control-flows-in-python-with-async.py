#!/usr/bin/python3

import asyncio

g = 1
async def control_flow_1():
    global g
    for i in range(10):
        print("thread 1 leaves", 3*i, g)
        await asyncio.sleep(0)
        print("thread 1 has reentered", 3*i, g)

async def control_flow_2():
    global g
    for i in range(6):
        print("thread 2", 5*i, g)
        await asyncio.sleep(0)
        g += 1

async def main():
    p1 = asyncio.create_task(control_flow_1())
    p2 = asyncio.create_task(control_flow_2())
    await p1
    await p2

asyncio.run(main())

