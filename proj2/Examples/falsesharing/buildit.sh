gcc -pthread -O2 -o falsesharing.nopad falsesharing.c
gcc -pthread -O2 -o falsesharing.pad -DUSE_PADDING falsesharing.c
gcc -pthread -O2 -o truesharing truesharing.c
