#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

// Thread data
typedef struct data
{
    pthread_t id;
    char *string;
} data;

// Prototypes
void* thread_print(void *d);
void* endless_thread(void *d);

int main(void)
{
    // Initialization
    int s;
    data thread_data[4] = {
        {1, "Hello from first thread"},
        {2, "Hello from second thread"},
        {3, "Hello from third thread"},
        {4, "Working endlessly..."}
    };
    
    // Creating pthreads
    for (int i = 0; i < 4; i++)
    {
        // Fourth thread
        if (i == 3)
            s = pthread_create(&thread_data[i].id, NULL, endless_thread, &thread_data[i]);
        
        // Default thread
        else
            s = pthread_create(&thread_data[i].id, NULL, thread_print, &thread_data[i]);
        
        // pthread creation fail
        if (s != 0)
        {
            printf("pthread_create failure");
            exit(EXIT_FAILURE);
        }
    }

    // Thread return variable
    void* thread_ret;

    // Waiting
    sleep(3);

    printf("Cancelation of threads\n");
    for (int i = 0; i < 4; i++)
    {
        pthread_cancel(thread_data[i].id);
        pthread_join(thread_data[i].id, &thread_ret);
        
        // PTHREAD_CANCELED Check
        if (thread_ret == PTHREAD_CANCELED) printf("Thread #%i was canceled\n", i+1);
    }
    
    return 0;
}

// Endless thread func
void* endless_thread(void *d)
{
    while (1)
    {
        printf("Process #4 is endless\n");
        sleep(1);
    }
    pthread_exit(EXIT_SUCCESS);
}

// Default thread func
void* thread_print(void *d) 
{
    printf("%s\n", ((data*) d)->string);
    pthread_exit(EXIT_SUCCESS);
}