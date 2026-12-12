// Pipe read/write indexes
#define FD_READ 0
#define FD_WRITE 1

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <string.h>

int main(void)
{
    // Example output 
    printf("> ps aux | grep root\n");
    
    // Pipe descriptor creation
    int fd[2];
    if (pipe(fd) == -1) 
    {
        printf("Pipe fd error!\n");
        return -1;
    }

    // Creating first child process
    // Child process get in "pid1" variable 0, while parent gets PID of this child
    pid_t pid1 = fork();
    if (pid1 == 0)
    {
        // Closing read descriptor and duplicating write-fd to STDOUT
        close(fd[FD_READ]);
        dup2(fd[FD_WRITE], STDOUT_FILENO);

        // Closing unused descriptor duplicat
        close(fd[FD_WRITE]);

        // Execute first command that replaces child`s code(code below will be replaced too)
        execlp("ps", "ps", "aux", NULL);
        
        // If exec for some reason failed this part will be executed
        perror("execlp ps");
        exit(EXIT_FAILURE);
    }
    
    // Second child
    pid_t pid2 = fork();
    if (pid2 == 0)
    {
        // Closing write-fd and duplicate read-fd to STDIN
        close(fd[FD_WRITE]);
        dup2(fd[FD_READ], STDIN_FILENO);
        close(fd[FD_READ]);

        // Executing grep
        execlp("grep", "grep", "root", NULL);
        
        perror("execlp grep");
        exit(EXIT_FAILURE);
    }

    // Closing parents FDs(in other case it will produce deadlock) 
    close(fd[FD_READ]); close(fd[FD_WRITE]);
    
    // Wait until all children processes die
    while(wait(NULL) > 0);

    printf("ps aux (PID:%i) | grep root (PID:%i) Completed\n", pid1, pid2);
    return 0;
}