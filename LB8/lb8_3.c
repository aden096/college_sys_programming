#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include <stdarg.h>

// fork_p abstraction
typedef struct fork_p
{
    pthread_mutex_t lock;
    int is_locked;
} fork_p;

// Philosofer object
typedef struct philosofer
{
    pthread_t tid;
    int id;
    int noodle_percent;
    fork_p *right_fork;
    fork_p *left_fork;
} philosofer;

// Prototypes
// void print_time();
// void print_forks_state();
void think(philosofer*);
void eat(philosofer*);
void forks_init(int, fork_p**);
void philosofers_init(int, philosofer**, fork_p*);
void grab_left_fork(philosofer*);
void grab_right_fork(philosofer*);
void *philosophizing(void*);
void return_forks(philosofer*);

// Global variables
const int N = 5;
philosofer *philosofers = NULL;
fork_p *forks = NULL;
char forks_state[N+1];

// Output synchro 
pthread_mutex_t atomic_lock;

int main(void)
{
    // Initialization
    forks_init(N, &forks);
    philosofers_init(N, &philosofers, forks);
    
    // Creating thread for each
    for (int i = 0; i < N; i++)
    {
        if (pthread_create(&(philosofers[i].tid), NULL, &philosophizing, philosofers+i) != 0)
        {
            printf("pthread_create error!\n");
            exit(EXIT_FAILURE);
        }
    }

    // Waiting when they finish eating
    for (int i = 0; i < N; i++)
    {
        pthread_join(philosofers[i].tid, NULL);
    }

    // Freeing allocated memory
    free(philosofers);
    free(forks);
    
    return 0;
}

void plog(const char *format, ...)
{
    time_t t = time(NULL);
    struct tm *current_time = localtime(&t);
    
    char buffer[50];

    strftime(buffer, sizeof(buffer), "%T", current_time);
    printf("[%s] ", buffer);

    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

void mutex_plog(const char *format, ...)
{
    va_list args;

    pthread_mutex_lock(&atomic_lock);

    plog("");

    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    pthread_mutex_unlock(&atomic_lock);
}

void update_forks_state()
{
    for (int i = 0; i < N; i++)
    {
        if (forks[i].is_locked) forks_state[i] = 'X';
        else forks_state[i] = 'O';
    }
}

void think(philosofer *p)
{
    mutex_plog("Philosofer %d thinking...\n", p->id);
    sleep(rand() % 10);
}

void eat(philosofer *p)
{
    mutex_plog("Philosofer %d eating...\n", p->id);
    sleep(rand() % 20);
    p->noodle_percent -= 20;
}

void forks_init(int n, fork_p **forks)
{
    *forks = calloc(n, sizeof(fork_p));
    if (forks == NULL) exit(EXIT_FAILURE);

    for (int i = 0; i < n; i++)
    {
        pthread_mutex_init(&(*forks)[i].lock, NULL);
        (*forks)[i].is_locked = 0;
    }
}

void philosofers_init(int n, philosofer **p, fork_p *forks)
{
    *p = calloc(n, sizeof(philosofer));
    if (p == NULL) exit(EXIT_FAILURE);
    
    for (int i = 0; i < n; i++)
    {
        (*p)[i].id = i+1;

        (*p)[i].noodle_percent = 100;

        (*p)[i].left_fork = &forks[i];

        (*p)[i].right_fork = &forks[(i + 1) % n];
    }
}

void grab_left_fork(philosofer *p)
{
    pthread_mutex_lock(&(p->left_fork->lock));
    pthread_mutex_lock(&atomic_lock);
    
    p->left_fork->is_locked = 1;

    update_forks_state();
    plog("Philosofer %d grab left fork\n%s\n", p->id, forks_state);
    
    pthread_mutex_unlock(&atomic_lock);
}

void grab_right_fork(philosofer *p)
{
    pthread_mutex_lock(&(p->right_fork->lock));
    pthread_mutex_lock(&atomic_lock);

    p->right_fork->is_locked = 1;
    
    update_forks_state();
    plog("Philosofer %d grab right fork\n%s\n", p->id, forks_state);
    
    pthread_mutex_unlock(&atomic_lock);
}

void return_forks(philosofer *p)
{
    // Trying to make function atomic
    pthread_mutex_lock(&atomic_lock);

    // Return left fork_p
    pthread_mutex_unlock(&(p->left_fork->lock));
    p->left_fork->is_locked = 0;
    
    // Return right fork_p
    pthread_mutex_unlock(&(p->right_fork->lock));
    p->right_fork->is_locked = 0;

    update_forks_state(); 
    plog("Philosofer %d put both forks\n%s\n", p->id, forks_state);

    // Trying to make function atomic
    pthread_mutex_unlock(&atomic_lock);
}

void *philosophizing(void *phil)
{
    
    philosofer *p = (philosofer*) phil;
    while (p->noodle_percent > 0)
    {
        think(p);

        // Grabing fork_ps
        grab_left_fork(p);
        grab_right_fork(p);

        eat(p);

        // Return fork_ps
        return_forks(p);
    }
    mutex_plog("Philosofer %d finished!\n", p->id);
    pthread_exit(EXIT_SUCCESS);
}