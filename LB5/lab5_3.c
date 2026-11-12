#define _POSIX_C_SOURCE 200809L
#define SECONDS_DEFAULT 5

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

// Log Interval
int seconds = SECONDS_DEFAULT;

// Handler flag
volatile int usr1_flag = 0;

// Config loader
void loadconf()
{
    // Configuration check and open
    FILE *conf = fopen("config.txt", "r");
    if (!conf)
    {
        perror("Config.txt.");
        return;
    }
    
    // Reading configuration
    char param[50]; int value = SECONDS_DEFAULT;
    while(fscanf(conf, "%s %d", param, &value) != EOF)
    {
        // Parameters settings
        if(strcmp(param, "info") == 0)
        {
            seconds = value;
        }
        else
        {
            printf("Unknown parameter: %s\n", param);
        }
        // ... //
    }

    printf("[CONFIG RELOADED] logLevel: \"info\", logInterval: %i\n", seconds);

    fclose(conf);
}

// Signal handler function
void signal_handler(int sig)
{
    if (sig == SIGUSR1)
    {
        usr1_flag = 1;
    }
}

int main()
{
    printf("Type \"kill -USR1 %i\" to reload configuration\n", getpid());

    // Configuring signal handling
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask); // Clearing signal mask set
    sa.sa_flags = SA_RESTART; // Restart interrupted system calls

    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }

    loadconf();
    while(1)
    {
        // Reload configuration and change flag back to false
        if(usr1_flag)
        {
            loadconf();
            usr1_flag = 0;
        }
        
        // Log info
        printf("[info] System message... (%i seconds)\n", seconds);
        sleep(seconds);   
    }

    return 0;
}