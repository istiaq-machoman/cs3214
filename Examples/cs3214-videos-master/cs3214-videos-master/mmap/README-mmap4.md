
mmap4 can be run in 2 modes:

./mmap4 < mmap4.c

Reads stdin, writes content to a `.persistent_data` file

./mmap4 -read

maps persistent data and outputs its content to stdout.
The cool part is that the code to do this does:

    for (i = 0; persistent_data[i] != 0 && i < PGSIZE; i++)
        fputc(persistent_data[i], stdout);

where `persistent_data` is defined as an ordinary global.
