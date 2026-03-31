gcc -fPIC -Wall -c verboselock.c
gcc -shared -o libverboselock.so.1.0.1 verboselock.o -ldl

gcc -no-pie -pthread -g deadlock.c -o deadlock

echo Test with
echo env LD_PRELOAD=./libverboselock.so.1.0.1 ./deadlock
