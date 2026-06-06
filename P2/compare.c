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

#ifndef DEBUG
#define DEBUG 0
#endif

#define MAXFILES 100000
#define EXPLICIT 1
#define NONEXPLICIT 0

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

//maintain a list of all the JSD results
typedef struct JSDResult {
    FileData *file1;
    FileData *file2;
    double combinedWC;
    double JSD;

} JSDResult;

/*-------------------------------------------------------------------------------------------*/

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

             if (DEBUG) printf("Incremented count of '%s' to %d\n", lowerWord, ptr->count);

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

        if (DEBUG) printf("Inserted '%s' (%s) as the first word\n", lowerWord, word);

    //word is before the first word
    } else if (strcmp(lowerWord, file->front->word) < 0) {
        newNode->next = file->front;
        file->front = newNode;

        if (DEBUG) printf("Inserted '%s' (%s) before '%s'\n", lowerWord, word, file->front->next->word);

    //traverse and find where to insert
    } else {
        Node *ptr = file->front;
        while (ptr->next != NULL && strcmp(lowerWord, ptr->next->word) > 0) {
            ptr = ptr->next;
        }
        newNode->next = ptr->next;
        ptr->next = newNode;

        if (DEBUG) printf("Inserted '%s' (%s) after '%s'\n", lowerWord, word, ptr->word);
    }

    return;
}

//after a file has been fully read, calculate the freq of every word in its WFD
void calculateFreqs(FileData *file){

    //skip empty files, warns user
    if(file->totalWords == 0){
        printf("Warning: File '%s' contains no words.\n", file->pathName);
        return;
    }

    //iterate and calculate frequency of each word count/total
    Node *ptr = file->front;
    while(ptr != NULL){
        ptr->frequency = (double) ptr->count / file->totalWords;
        ptr = ptr->next;
    }
    return;
}

//calculate the JSD between two files KLD's and mean distribution
double calculateJSD(FileData *file1, FileData *file2) {
    Node *ptr1 = file1->front;
    Node *ptr2 = file2->front;

    double kld1 = 0.0;
    double kld2 = 0.0;
    double JSD = 0.0;

    while(ptr1 != NULL || ptr2 != NULL){
        double freq1 = 0.0;
        double freq2 = 0.0;
        double mean = 0.0;
        int compare;

        //compare the current word between files:
        //file2 has remaining words
        if (ptr1 == NULL){
            compare = 1;
        
        //file1 has remaining words
        } else if (ptr2 == NULL) {
            compare = -1;

        //both have remaining words, compare if same word or not
        } else {
            compare = strcmp(ptr1->word, ptr2->word);
        }

        //get the frequencies of each word from each file:
        //world only in file2
        if (compare > 0){
            freq1 = 0.0;
            freq2 = ptr2->frequency;
            ptr2 = ptr2->next;

        //word only in file1
        } else if (compare < 0) {
            freq1 = ptr1->frequency;
            freq2 = 0.0;
            ptr1 = ptr1->next;

        //same word in both files
        } else {
            freq1 = ptr1->frequency;
            freq2 = ptr2->frequency;
            ptr1 = ptr1->next;
            ptr2 = ptr2->next;
        }
        mean = (freq1 + freq2) / 2;

        //sum the klds for each file
        if (freq1 > 0.0) {
            kld1 = kld1 + (freq1 * log2(freq1 / mean));
        }
        if (freq2 > 0.0) {
            kld2 = kld2 + (freq2 * log2(freq2 / mean)); 
        }
    }

    //compute jsd
    JSD = sqrt((0.5 * kld1) + (0.5 * kld2));
    return JSD;
}

//compare two jsds word counts for sorting purposes
int compareJSD(const void *j1, const void *j2){
    const JSDResult *jsd1 = j1;
    const JSDResult *jsd2 = j2;

    //results are printed in DECREASING combined word counts
    if (jsd1->combinedWC < jsd2->combinedWC) {
        return 1;
    } else if (jsd1->combinedWC > jsd2->combinedWC) {
        return -1;
    } else {
        return 0;
    }
}

/*-------------------------------------------------------------------------------------------*/
//posix and unix related functions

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

//add a file to the file list if it ends with .txt and doesnt start with .
void processFile(FileData *fileList, char *fileName, int explicit){
    int nameLen = strlen(fileName);
    int suffixStart = nameLen - 4;
    char *baseName = strrchr(fileName, '/');

    //skip to end of path name if in a directory path
    if (baseName) {
        baseName = baseName + 1;
    } else {
        baseName = fileName;
    }

    //skip files beginning with . or ..
    if (!explicit && baseName[0] == '.'){
        if (DEBUG) printf("Skipped over file %s\n", fileName);
        return;
    }

    //skip explicit files and files not ending in .txt, which must be over 4 chars long
    if (!explicit && (nameLen < 4 || strcmp(fileName + suffixStart, ".txt") != 0)){
        if (DEBUG) printf("Skipped over file %s\n", fileName);
        return;
    }
    
    //add file into fileList
    FileData *newFile = &fileList[filesCount];
    filesCount++;

    newFile->pathName = strdup(fileName);
    newFile->front = NULL;
    newFile->totalWords = 0;

    if (DEBUG) printf("Added file %s to file list in index %d\n", fileName, filesCount);
    return;
}

//recursively search directories for files to add to the filelist
void processDir(FileData *fileList, char *dirPath){
    DIR *dir = opendir(dirPath);
    int dirPathLen = strlen(dirPath);
    struct dirent *entry;

    if (dir == NULL) {
        perror(dirPath);
    }

    //read the directory
    while ((entry = readdir(dir))){

        //skip over any directories starting with . or ..
        if (entry->d_name[0] == '.'){
            continue;
        }

        struct stat statpath;
        int entryLen = strlen(entry->d_name);
        char *entryPath = (char *) malloc(entryLen + dirPathLen + 2);

        //save entry path
        sprintf(entryPath, "%s/%s", dirPath, entry->d_name);
        if (stat(entryPath, &statpath) != 0) {
            perror(entryPath);
            free(entryPath);
            continue;
        }

        //traverse subdirectories
        if (S_ISDIR(statpath.st_mode)) {
            processDir(fileList, entryPath);
            free(entryPath);

        //process files in the current directory, not explicit so needs checks
        } else if (S_ISREG(statpath.st_mode)) {
            processFile(fileList, entryPath, NONEXPLICIT);
            free(entryPath);
        
        //nothing, free it
        } else {
            free(entryPath);
        }
    }
    closedir(dir);
}

/*-------------------------------------------------------------------------------------------*/

int main(int argc, char **argv) {

    //phase one: 
    //recursively traverses directories and reads files to find the WFD for each requested file
    FileData *fileList = (FileData *) malloc(sizeof(FileData) * MAXFILES);
    if (fileList == NULL) {
        fprintf(stderr, "Memory allocation failed for file list\n");
        exit(EXIT_FAILURE);
    }
    
    //if directory, recurse on it, if its a file, process the file explicitly
    struct stat statpath;
    for (int i = 1; i < argc; i++) {
        char *path = argv[i];

        //check if the path is valid
        if (stat(path, &statpath) != 0) {
            perror(path);
            continue;
        }

        //traverse given directories
        if (S_ISDIR(statpath.st_mode)) {
            processDir(fileList, path);

        //process files explicitly, dont need txt check or . check
        } else if (S_ISREG(statpath.st_mode)) {
            processFile(fileList, path, EXPLICIT);
        }        
    }

    //if less than 2 files, err and quit
    if (filesCount < 2) {
        for (int i = 0; i < filesCount; i++) {
            freeWordList(&fileList[i]);
            free(fileList[i].pathName);
        }
        free(fileList);

        printf("Not enough files to compare. Exiting compare...\n");
        exit(EXIT_FAILURE);
    }

    //read every file added to the fileList and update its WFDs
    for (int i = 0; i < filesCount; i++) {
        readFile(&fileList[i]);
        calculateFreqs(&fileList[i]);

        if (DEBUG) printWordList(&fileList[i]);
    }


    //phase two:
    //computes the mean freq, KLD, and JSD for every pair of files (n * n-1)/2
    int pairsCount = ((filesCount * (filesCount - 1)) / 2);
    JSDResult *JSDList = (JSDResult *) malloc(sizeof(JSDResult) * pairsCount);
    int k = 0;
    for (int i = 0; i < filesCount; i++){
        for (int j = i + 1; j < filesCount; j++){
            FileData *file1 = &fileList[i];
            FileData *file2 = &fileList[j];

            JSDList[k].file1 = file1;
            JSDList[k].file2 = file2;
            JSDList[k].combinedWC = file1->totalWords + file2->totalWords;
            JSDList[k].JSD = calculateJSD(file1, file2);
            k++;
        }
    }

    //sort the results by using qsort()
    qsort(JSDList, pairsCount, sizeof(JSDResult), compareJSD);

    //print the results
    for (int i = 0; i < pairsCount; i++){
        double JSD = JSDList[i].JSD;
        char *fileName1 = JSDList[i].file1->pathName;
        char *fileName2 = JSDList[i].file2->pathName;
        printf("%0.6f %s %s\n", JSD, fileName1, fileName2);
    }
    
    //cleanup
    for(int i = 0; i < filesCount; i++){
        freeWordList(&fileList[i]);
        free(fileList[i].pathName);
    }
    free(fileList);
    free(JSDList);

    return EXIT_SUCCESS;
}