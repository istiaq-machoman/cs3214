/* Prototype of pipe-based jobserver
 * See https://www.phoronix.com/scan.php?page=news_item&px=Linux-Pipe-Parallel-Job-Opt
 * @author godmar CS 3214 Spring 2020
 */
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <sys/time.h>

const int READ_END = 0;
const int WRITE_END = 1;

int
main()
{
    int pipefd[2];
    // create one pipe
    int rc = pipe(pipefd);
    if (rc == -1)
        perror("pipe"), exit(1);

    // spawn 8 children 
    for (int i = 0; i < 8; i++) {
        if (fork() == 0) {
            // child code
            close(pipefd[WRITE_END]);
            char buf[1];
            int jobcounter = 0;
            // each child reads 1 byte
            while (1) {
                int rc = read(pipefd[READ_END], buf, sizeof buf);
                if (rc == 0 || rc == -1) {
                    printf("child %d did a total of %d jobs!\n", getpid(), jobcounter);
                    exit(0);
                }
                assert (rc == 1);
                // printf("child %d got a job!\n", getpid());
                jobcounter++;
                // this is where it would do the job
                struct timespec duration = { .tv_sec = 0, .tv_nsec = 100000 };
                nanosleep(&duration, NULL);
            }
        }
    }
    // dole out 100 jobs
    for (int i = 0; i < 100; i++) {
        char * buf = "X";
        if (write(pipefd[WRITE_END], buf, 1) != 1)
            perror("write");
    }
    // we should wait for our children, but ...
    printf("all jobs distributed, letting orphans/zombies be picked up by init\n");
}
