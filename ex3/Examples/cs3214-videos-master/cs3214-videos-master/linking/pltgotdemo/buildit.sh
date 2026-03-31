echo building
gcc -shared -O2 -fPIC -c shlib.c
gcc -shared -O2 -fPIC -S shlib.c
gcc -shared -O2 -o shlib.so shlib.o

gcc -O2 -S main.c 
gcc -O2 main.c -o main shlib.so

echo running ldd
env LD_LIBRARY_PATH=. ldd ./main

echo running main
env LD_LIBRARY_PATH=. ./main

