// Branch styles
#define LAST 1
#define MID 2
#define SOLID 3
#define CLEAR 4

#include <stdlib.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/types.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

// Visualize branch array
unsigned char tree_structure[PATH_MAX];

// Counters, directory_count set to 1, cause we start counting from ./
long directory_count = 0;
long files_count; 

// Prototypes
int check_dir(char* path);
void retrieve_dir_tree(char *directory, int level);
void print_branch(int level);
void print_results();

int main(int argc, char* argv[])
{
    char* target_dir = ".";
    switch (argc)
    {
    case 2:
        if(!check_dir(argv[1])) { printf("%s [error opening dir]\n", argv[1]); break; }
        target_dir = argv[1];
    case 1:
        directory_count++;
        printf("%s\n", target_dir);
        retrieve_dir_tree(target_dir, 0);
        break;
    default:
        printf("Usage: tree [optional path]\n");
        return 1;
    }

    // Results
    print_results();
    return 0;
}

// Checks if dir exists
int check_dir(char* path)
{
    struct stat sb;
    if(stat(path, &sb))
    {
        // If path is a directory
        if(sb.st_mode == S_IFDIR) return 1;
        else return 0;
    }
    else return -1;
}

// Visualizing branches
void print_branch(int level)
{
    for (int i = 0; i <= level; i++)
    {
        if (tree_structure[i] == SOLID)
            printf("│   ");
        else if (tree_structure[i] == MID)
            printf("├── ");
        else if (tree_structure[i] == LAST)
            printf("└── ");
        else if (tree_structure[i] == CLEAR)
            printf("    ");
    }
}

// Exploring tree
void retrieve_dir_tree(char *directory, int level)
{
    // List of dir elements
    struct dirent **namelist;
    
    // Getting dir content in alphabetical order and number of elements
    int n = scandir(directory, &namelist, NULL, alphasort);
    if (n == -1) perror("SCANDIR ERR: ");

    // For each dir element
    for (int i = 0; i < n; i++)
    {
        // Skipping ./ and ../
        if(namelist[i]->d_name[0] == '.') continue;
        
        // Setting up branch styles
        if (i == n-1) 
            tree_structure[level] = LAST;
        else 
            tree_structure[level] = MID;

        // Drawing branches and nodes(dirname)
        print_branch(level);
        printf("%s\n", namelist[i]->d_name);
        
        // If current element is a directory then recursively explore it
        if(namelist[i]->d_type == DT_DIR)
        {
            directory_count++;
         
            // If current dir is last, then we shouldnt continue that branch
            if (i != n - 1)
                tree_structure[level] = SOLID;
            else 
                tree_structure[level] = CLEAR;

            // Next path forming and recursive call
            char next_dir[PATH_MAX];
            snprintf(next_dir, sizeof(next_dir), "%s/%s", directory, namelist[i]->d_name);
            retrieve_dir_tree(next_dir, level + 1);
        }
        else files_count++;
    }
}

void print_results()
{
    printf("%ld directories, %ld files\n", directory_count, files_count);
}