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

/*-------------------------------------------------------------------------------------------*/

//linked list to maintain word list of file (WFD)
typedef struct Node {
    char *word;
    int count;
    double frequency;

    struct Node *next;
} Node;

//each file has its own front and total word count
typedef struct FileData {
    char *pathName;
    Node *front;
    double totalWords;

} FileData;

//keep track of total number of files being read
int filesCount = 0;

//helper to convert words to lowercase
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

//helper to free the linked list after processing a file
void freeWordList(FileData *file) {
    Node *ptr = file->front;
    while (ptr != NULL) {
        Node *temp = ptr;
        ptr = ptr->next;
        free(temp->word);
        free(temp);
    }
    file->front = NULL;
    return;
}

//helper to print the wfd of a file for debugging
void printWordList(FileData *file) {
    Node *ptr = file->front;
    double sumFreq = 0.0;
    while (ptr != NULL) {
        printf("Word: '%s', Count: %d, Frequency: %.6f\n", ptr->word, ptr->count, ptr->frequency);
        sumFreq += ptr->frequency;
        ptr = ptr->next;
    }
    //should print 1.0 or close
    printf("Sum of frequencies: %.5f\n", sumFreq);
    return;
}

/*-------------------------------------------------------------------------------------------*/

//insert a word into word list in lexographic order
void insertWord(FileData *file, char *word) {
    //word inserted, increment total
    file->totalWords++;

    Node *newNode = (Node *) malloc(sizeof(Node));
    if (newNode == NULL) {
        fprintf(stderr, "Memory allocation failed for new node\n");
        exit(EXIT_FAILURE);
    }
   
    //convert the given word to lowercase and remove non alphanumerics or non -'s
    char *lowerWord = toLowerCase(word);

    //if nothing remains after lowercasing, do not add to wfd
    if (lowerWord[0] == '\0') {
        free(lowerWord);
        free(newNode);
        file->totalWords--;
        return;
    }

    //check if the word already exists in the list, if yes, update count and frequency
    Node *ptr = file->front;
    while (ptr != NULL) {
        if (strcmp(lowerWord, ptr->word) == 0) {
            ptr->count++;

            free(lowerWord);
            free(newNode);

            return;
        }
        ptr = ptr->next;
    }

    //word is a new word, insert it into the list
    newNode->word = lowerWord;
    newNode->count = 1;
    newNode->frequency = 0.0;

    //no front, create
    if (file->front == NULL){
        file->front = newNode;
        newNode->next = NULL;

    //word is before the first word
    } else if (strcmp(lowerWord, file->front->word) < 0) {
        newNode->next = file->front;
        file->front = newNode;

    //traverse and find where to insert
    } else {
        Node *ptr = file->front;
        while (ptr->next != NULL && strcmp(lowerWord, ptr->next->word) > 0) {
            ptr = ptr->next;
        }
        newNode->next = ptr->next;
        ptr->next = newNode;

    }

    return;
}

//after a file has been fully read, calculate the freq of every word in its WFD
void calculateFreqs(FileData *file){
    Node *ptr = file->front;
    while(ptr != NULL){
        ptr->frequency = (double) ptr->count / file->totalWords;
        ptr = ptr->next;
    }
    return;
}

//read the file and add its contents to its WFD
void readFile(FileData *file){
    //open the file to read
    int fd = open(file->pathName, O_RDONLY);
    if (fd < 0) {
        perror(file->pathName);
        return;
    }

    //cant assume word length, start with capacity 128 chars and grow if needed
    char buffer[4096];
    int wordLen = 0;
    int wordCapacity = 128;
    char *word = (char *) malloc(wordCapacity);
    if (word == NULL){
        printf("Memory allocation failed for reading file\n");
        close(fd);
        exit(EXIT_FAILURE);
    }

    //read the file by spaces
    ssize_t bytes;
    while ((bytes = read(fd, buffer, sizeof(buffer))) > 0){

        for (int i = 0; i < bytes; i++){
            char c = buffer[i];

            //write c from buffer into word, only if its alphanumeric or -
            //this is double checked in toLowerCase(); on insertion
            if(isalnum(c) || c == '-'){
                
                //grow capacity if need be
                if (wordLen + 2 > wordCapacity){
                    wordCapacity *= 2;
                    char *temp = realloc(word, wordCapacity);

                    if(temp == NULL){
                        printf("Memory allocation failed for reading file\n");
                        free(word);
                        close(fd);
                        return;
                    }
                    word = temp;
                }

                word[wordLen] = c;
                wordLen++;

            //spaces = new word, reset
            } else if (isspace(c)){
                if (wordLen > 0){
                    word[wordLen] = '\0';
                    insertWord(file, word);
                    wordLen = 0;
                }
            }
        }
    }

    //catch any leftovers
    if (wordLen > 0){
        word[wordLen] = '\0';
        //totalFiles is incremented in insert
        insertWord(file, word);
    }
    
    free(word);
    close(fd);
    return;
}



//test file "test.txt"
int main (int argc, char **argv) {
    FileData *file = (FileData *) malloc(sizeof(FileData));
    file->pathName = argv[1];
    file->front = NULL;
    file->totalWords = 0;

    readFile(file);
    calculateFreqs(file);
    printWordList(file);

    if(strcmp(argv[1], "test.txt") == 0){
        printf("\nExpected order for file 'test.txt' is:\n");
        printf("a -> am -> brown -> dog -> fox -> i -> jumps -> lazy -> over -> quick -> the\n");
    }

    freeWordList(file);
    free(file);
    return EXIT_SUCCESS;
}
