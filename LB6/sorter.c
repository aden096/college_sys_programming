// File flag
#define OTHER 'o'
#define DOC 'd'
#define PDF 'P'
#define IMG 'i'
#define SOURCE 'S'
#define MUSIC 'm'
#define VIDEO 'v'
#define ARCHIVES 'a'

// Libs
#include <stdlib.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/types.h>
#include <string.h>
#include <strings.h>
#include <getopt.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/sendfile.h>
#include <stdarg.h>
#include <errno.h>

// Global variables
char source[PATH_MAX];
char dest[PATH_MAX];
static FILE *log_file = NULL;

char *documents[] = {".docx", ".doc", ".md", ".txt", NULL};
char *images[] = {".png", ".jpeg", ".jpg", ".tiff", ".gif", NULL};
char *sources[] = {".c", ".h", ".cpp", ".py", ".go", NULL};
char *music[] = {".mp3", ".flac", ".ogg", ".wav", ".opus", NULL};
char *video[] = {".mp4", ".avi", ".mov", NULL};
char *archives[] = {".zip", ".rar", ".7z", NULL};

// Prototypes
int loginit(const char* filename);
void logclose();
void printlog(const char *format, ...);
char* get_resolved_path(char* path);
void file_sort(char* source);
char* home_resolve(char*, char*, size_t);
int inarr(char* target, char** arr, int (*compare)(const char*, const char*));

int main(int argc, char *argv[])
{
    // Long flag options
    struct option options[] = {
        {"source", required_argument, NULL, 0},
        {"dest", required_argument, NULL, 1},
        {0, 0, 0, 0}
    };
    
    // Initializing logging
    if(loginit("sort_report.log") == -1) printf("LOG INITIALIZATION FAILED.\n");

    int opt;
    while((opt = getopt_long_only(argc, argv, "", options, NULL)) != -1)
    {
        switch (opt)
        {
        case 0:
            // Source must exist and try to resolve it
            home_resolve(optarg, source, PATH_MAX);
            char* ptr_source = realpath(source, source);
            if (ptr_source == NULL)
            {
                // Resolving failed, path doesnt exist  
                printlog("PATH RESOLVE ERR: %s\n", strerror(errno));
                exit(1);
            }
            break;
        case 1:
            // Destination dir may not exist, try resolve it, on fail create it
            home_resolve(optarg, dest, PATH_MAX);
            printf("%s \n", dest);
            char *ptr = realpath(dest, dest); 
            if (ptr == NULL)
            {
                if(mkdir(dest, 0777)) 
                {
                    // Fail to create directory
                    printlog("MAKE DIR ERR: %s\n", strerror(errno));
                    exit(1);
                }
            }
            break;
        default:
            abort();
        }
    }
    printlog("Source: %s, Destination: %s\n", source, dest);
    file_sort(source);
    logclose();
}

int loginit(const char* filename)
{
    log_file = fopen(filename, "w");
    if (log_file == NULL) return -1;
    else return 1;
}

void logclose()
{
    if (log_file != NULL) fclose(log_file);
    log_file = NULL;
}

void printlog(const char *format, ...)
{
    va_list args;

    // Printing to stdout
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    // Printing to log file
    if (log_file)
    {
        va_start(args, format);
        vfprintf(log_file, format, args);
        va_end(args);
        
        // Print to file immidiatly
        fflush(log_file);
    }
}

// Resolves ~ char in path
char* home_resolve(char* path, char* resolved, size_t resolved_size)
{
    if (resolved == NULL)
    {
        resolved_size = PATH_MAX;
        resolved = malloc(sizeof(char) * PATH_MAX);
        if (resolved == NULL)
            return NULL;
    }

    // Home symbol resolving
    if (path[0] == '~')
        // Append home dir in front of path
        snprintf(resolved, resolved_size, "%s%s", getenv("HOME"), path+1); 
    
    // if path doesnt contain ~ then just copy it
    else strcpy(resolved, path);

    return resolved;
}

char categorize_file(char *filename)
{
    char *ext_ptr = strrchr(filename, '.');
    if (ext_ptr == NULL) return OTHER;
    else if (strcasecmp(".pdf", ext_ptr) == 0) return PDF;    
    else if (inarr(ext_ptr, documents, strcasecmp)) return DOC;    
    else if (inarr(ext_ptr, sources, strcasecmp)) return SOURCE;    
    else if (inarr(ext_ptr, images, strcasecmp)) return IMG;    
    else if (inarr(ext_ptr, archives, strcasecmp)) return ARCHIVES;    
    else if (inarr(ext_ptr, music, strcasecmp)) return MUSIC;    
    else if (inarr(ext_ptr, video, strcasecmp)) return VIDEO;    
    return OTHER;
}

// Move file to correspond folder
void move_file(char *filepath, char flag)
{
    char dest_path[PATH_MAX]; 

    if(flag == DOC)             snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Documents");
    else if(flag == PDF)        snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "PDFs");
    else if(flag == SOURCE)     snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Sources");
    else if(flag == IMG)        snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Images");
    else if(flag == MUSIC)      snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Music");
    else if(flag == VIDEO)      snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Videos");
    else if(flag == ARCHIVES)   snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Archives");
    else                        snprintf(dest_path, sizeof(dest_path), "%s/%s", dest, "Other");

    // Create directory folder if it isnt 
    mkdir(dest_path, 0777);

    // Appending filename to destination path
    strcat(dest_path, strrchr(filepath, '/'));

    // Transfering file
    if(rename(filepath, dest_path))
        printlog("MV ERR: %s\n", strerror(errno));
    else
        printlog("Moved: %s --> %s\n", filepath, dest_path);
}

void file_sort(char* source)
{
    // List of dir elements
    struct dirent **namelist;
    
    // Getting dir content in alphabetical order and number of elements
    int n = scandir(source, &namelist, NULL, alphasort);
    
    for (int i = 0; i < n; i++)
    {
        // Skipping ./ and ../
        if(namelist[i]->d_name[0] == '.') continue;

        // If current element is a directory then recursively explore it
        if(namelist[i]->d_type == DT_DIR)
        {
            // Next path forming and recursive call
            char next_dir[PATH_MAX];
            snprintf(next_dir, sizeof(next_dir), "%s/%s", source , namelist[i]->d_name);
            file_sort(next_dir);
        }
        else if (namelist[i]->d_type == DT_REG)
        {
            char filepath[PATH_MAX];
            snprintf(filepath, sizeof(filepath), "%s/%s", source , namelist[i]->d_name);
            move_file(filepath, categorize_file(namelist[i]->d_name));
        }
    }
}

// Check if some c-string in array
int inarr(char* target, char** arr, int (*compare)(const char*, const char*))
{
    for (int i = 0; arr[i] != NULL; i++)
    {
        if (compare(target, arr[i]) == 0) return 1;
    }
    return 0;
}