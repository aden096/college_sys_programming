// Needed for sigaction visibility in C standart, without it VS Code(IntelliSense) wont know about it
#define _POSIX_C_SOURCE 200809L
#define BUFFER_SIZE 100

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <execinfo.h>

// Global flag, shouldnt be optimized.
// Without volatile it may cause some unpredictible situations.
volatile int quit_flag = 0;

// Handler function
void handle_signal(int sig) {
    // Changing flag(async-signal safe operation)
    if (sig == SIGQUIT) {
        quit_flag = 1;
    }
}

int main(void) {

    // Getting PID of process
    int pid = getpid();
    printf("Program was started. Process PID: %i\n", pid);
    printf("Prompt for sending signal from another terminal:\n\t kill -3 %i\n", pid);
    
    // Sigaction struct
    struct sigaction sa;

    // Setting created handler 
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask); // Clearing signal mask set
    sa.sa_flags = SA_RESTART; // Restart interrupted system calls

    // Register handler for SIGQUIT
    if (sigaction(SIGQUIT, &sa, NULL) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }

    // Waiting for SIGQUIT signal. 
    printf("Waiting for SIGQUIT... (Press Ctrl + \\ in terminal)\n");
    while (!quit_flag) {
        // Pausing program until it will interrupted be signal
        pause();
    }

    // Traceback
    printf("\n--- Stack Trace (SIGQUIT) ---\n");
    
    void *buffer[BUFFER_SIZE];
    // Writes backtrace to buffer and returns number of entries
    int nadresses = backtrace(buffer, BUFFER_SIZE);

    // Converting backtrace into text and printing it into Standart Input(into current Terminal window)
    backtrace_symbols_fd(buffer, nadresses, STDIN_FILENO);

    return 0;
}