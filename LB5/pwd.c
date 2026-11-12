#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <getopt.h>

int main(int argc, char *argv[])
{
    // Error messaging flag
    opterr = 0;
    
    // If program started without any arguments
    if (argc == 1)
    {
        printf("%s\n", getenv("PWD"));
        return 0;
    }
    
    // Long arguments options
    struct option options[] = {
    //    name    arg_requirement   flag   return
        {"help",    no_argument,    NULL,   256 },
        {"version", no_argument,    NULL,   257 },
        {"author",  no_argument,    NULL,   258 },
        {0,         0,              0,      0   } 
    };

    // Processed argument
    int opt = 0;
    
    //                                   short  long  index_var
    while((opt = getopt_long(argc, argv, "LP", options, NULL)) != -1)
    {
        switch (opt)
        {
        case 'L':
            printf("%s\n",getenv("PWD"));
            break;
        case 'P':
            printf("%s\n", realpath(".", NULL));
            break;
        case 256:
            printf("Usage: ./repwd [OPTIONS]\n");
            printf("\t-L, logical path\n");
            printf("\t-P, absolute path\n");
            printf("\t--help, help message\n");
            printf("\t--version, version info\n");
            printf("\t--author, author info\n");
            break;
        case 257:
            printf("Re:PWD ver. 1.0.0\n");
            break;
        case 258:
            printf("Author: Aivazian Denys(aden096)\nStudy Group: KI-23-1/9-79\n");
            break;
        
        // Unknown flag
        case '?':
            printf("Unknown flag \"%s\" \n", argv[optind-1]);
            return 1;
        default:
            abort();
        }
    }
    return 0;
}