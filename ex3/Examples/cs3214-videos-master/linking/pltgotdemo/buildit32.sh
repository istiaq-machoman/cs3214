echo building
gcc -m32 -shared -O2 -fPIC -c shlib.c -o shlib32.o
gcc -m32 -shared -O2 -fPIC -S shlib.c -o shlib32.s
gcc -m32 -shared -O2 -fPIC -o shlib32.so shlib32.o

gcc -m32 -O2 -S main.c -o main32.s
gcc -m32 -O2 main.c -o main32 shlib32.so

echo running ldd
env LD_LIBRARY_PATH=. ldd ./main32

echo running main
env LD_LIBRARY_PATH=. ./main32

