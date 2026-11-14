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

// Visualize branch array
char tree_structure[PATH_MAX];

// Counters, directory_count set to 1, cause we start counting from ./
long directory_count = 1;
long files_count; 

// Prototypes
void retrieve_dir_tree(char *directory, int level);

// TODO: add some error handling
// TODO: Passing path as argument

int main()
{
    // Current directory
    printf(".\n");

    // Retrieving directory tree
    retrieve_dir_tree(".", 0);
    
    // Results
    printf("%ld directories, %ld files\n", directory_count, files_count);
    return 0;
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