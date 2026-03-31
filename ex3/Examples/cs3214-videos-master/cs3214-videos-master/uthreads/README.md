
This directory contains a small cooperative user-level
threading package with support for thread creation, joining,
and mutexes and semaphores.

It is build on top of the (now deprecated) POSIX.1-2001
functions 'makecontext' and 'swapcontext'.


---

The examples multiple-control-flows-in-javascript.js
and multiple-control-flows-in-python.py show how to use
the generator/'yield' to implement multiple flows of control

Note that this example does not show how to use 'yield'
to generate values each time execution leaves a function.
(The 'yield' statements do not produce any values.) 
