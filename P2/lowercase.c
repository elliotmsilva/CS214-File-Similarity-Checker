#include <stdio.h>
#include <stdlib.h>

//strings and calculations
#include <string.h>
#include <math.h>
#include <ctype.h>

//files and directories
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

char* toLowerCase(char *word) {
    char *lowerWord = (char *) malloc(strlen(word) + 1);
    
    if (lowerWord == NULL) {
        fprintf(stderr, "Memory allocation failed for lowercase word\n");
        exit(EXIT_FAILURE);
    }

    //skip over non-charas (excluding numbers and hyphens)
    int c = 0;
    for (int i = 0; word[i]; i++) {
        if ((isalnum(word[i])) || (word[i] == '-')) {
            lowerWord[c] = tolower(word[i]);
            c++;
        }
    }

    lowerWord[c] = '\0';
    return lowerWord;
}

int main(int argc, char **argv) {
    char *lower = toLowerCase(argv[1]);

    printf("%s\n", lower);
    free(lower);
    return EXIT_SUCCESS;
}