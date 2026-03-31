#include <pthread.h>
#include <stdio.h>

const char *RED = "red";
const char *GREEN = "green";
const char *BLUE = "blue";

pthread_key_t thread_color;
static void announce_color()
{
    printf("my color is %s\n", (char *)pthread_getspecific(thread_color));
}

static void * thread_function(void *_color) {
    pthread_setspecific(thread_color, _color);
    announce_color();
    return 0;
}

int
main()
{
    pthread_key_create(&thread_color, NULL);
    pthread_t t[3];
    pthread_create(&t[0], NULL, thread_function, (void *)RED);
    pthread_create(&t[1], NULL, thread_function, (void *)GREEN);
    pthread_create(&t[2], NULL, thread_function, (void *)BLUE);
    announce_color();
    for (int i = 0; i < 3; i++)
        pthread_join(t[i], NULL);
}

