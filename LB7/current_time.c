#include <time.h>
#include <stdio.h>

char *filename = "time.log";

int main(int argc, char *argv[])
{
    if (argc == 2) filename = argv[1];
    if (argc > 2) 
    {printf("Failed.\n");return -1;}

    // Pointer to time object
    struct tm* ptr;
    
    // Get time
    time_t t = time(NULL);
    
    // In local timezone
    ptr = localtime(&t);

    FILE *file = fopen(filename, "a+");

    if (!file) {
        printf("Cant open \"%s\".\n", filename);
        return 1;
    }

    // Printing log
    fprintf(file, "%s", asctime(ptr));   
    
    fclose(file);
    return 0;
}