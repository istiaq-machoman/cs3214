#!/usr/bin/python3

def control_flow_1():
    for i in range(10):
        print("thread 1", 3*i)
        yield

def control_flow_2():
    for i in range(6):
        print("thread 2", 5*i)
        yield

flows = [control_flow_1(), 
         control_flow_2()]

while len(flows) > 0:
    for flow in flows:
        try:
            next(flow)
        except StopIteration:
            flows.remove(flow)

