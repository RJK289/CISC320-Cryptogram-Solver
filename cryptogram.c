#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> 

/* defining maximums for my sanity */
#define MAX_DICT       100000      
#define MAX_WORD_LEN   32          
#define MAX_WORDS      50          
#define MAX_LINE_LEN   256         
#define MAX_SOLUTIONS  10000       

/* dictionary storage */
char dict[MAX_DICT][MAX_WORD_LEN + 1];
int dictCount = 0;

/* cryptogram storage */
char cipherLine[MAX_LINE_LEN + 1];
char cipherWords[MAX_WORDS][MAX_WORD_LEN + 1];
int numWords = 0;
int lineLen = 0;

/* global solutions storage */
char solutions[MAX_SOLUTIONS][MAX_LINE_LEN + 1];
int solutionCount = 0;

/* Load the dictionary from dictionary.txt (please work)*/
void load_dictionary(void) {
    FILE *f = fopen("dictionary.txt", "r");
    if (!f) {
        fprintf(stderr, "Could not open dictionary.txt\n");
        exit(1);
    }

    char buf[128];
    while (dictCount < MAX_DICT && fscanf(f, "%127s", buf) == 1) {
        int len = (int)strlen(buf);
        if (len == 0 || len > MAX_WORD_LEN) {
            /* skip words that are too long */
            continue;
        }

        /* lowercase letters only */
        int valid = 1;
        for (int i = 0; i < len; i++) {
            if (!islower((unsigned char)buf[i])) {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            continue;
        }

        strcpy(dict[dictCount], buf);
        dictCount++;
    }

    fclose(f);
}

/* Split the cipher line into words */
void split_cipher_words(void) {
    int i;
    int wlen = 0;
    char buf[MAX_WORD_LEN + 1];

    numWords = 0;

    for (i = 0; i <= lineLen; i++) {
        char c = cipherLine[i];

        if (c != ' ' && c != '\0') {
            if (wlen < MAX_WORD_LEN) {
                buf[wlen++] = c;
            }
        } else {
            if (wlen > 0) {
                buf[wlen] = '\0';
                if (numWords < MAX_WORDS) {
                    strcpy(cipherWords[numWords], buf);
                    numWords++;
                }
                wlen = 0;
            }
        }
    }
}

/* full solution, by decoding the entire original cipher line */

void record_solution(int mapC2P[26]) {
    if (solutionCount >= MAX_SOLUTIONS) {
        return;
    }

    char decoded[MAX_LINE_LEN + 1];

    for (int i = 0; i < lineLen; i++) {
        char c = cipherLine[i];
        if (c == ' ') {
            decoded[i] = ' ';
        } else if (c >= 'a' && c <= 'z') {
            int idx = c - 'a';
            if (mapC2P[idx] == -1) {
                /* unmapped letter (should not happen in a full solution, if I did this correctly, but who knows) */
                decoded[i] = '?';
            } else {
                decoded[i] = (char)('a' + mapC2P[idx]);
            }
        } else {
            decoded[i] = c;
        }
    }
    decoded[lineLen] = '\0';

    strcpy(solutions[solutionCount], decoded);
    solutionCount++;
}

/* Backtracking search over words and dictionary candidates */
/* mapC2P, mapping from cipher letter index to plain letter index */
/* mapP2C, reverse mapping from plain letter index to cipher index */

/* 11/10/25 update, why does mapC2P not work, figure out later */

/* 11/11/25 update, mapC2P finally works, but I think I broke mapP2C. Fix later */

/* 11/12/25 update, it all works! */

void search(int wordIndex, int mapC2P[26], int mapP2C[26]) {
    if (wordIndex == numWords) {
        record_solution(mapC2P);
        return;
    }

    char *cipher = cipherWords[wordIndex];
    int len = (int)strlen(cipher);

    /* try every dictionary word with the same length */
    for (int d = 0; d < dictCount; d++) {
        if ((int)strlen(dict[d]) != len) {
            continue;
        }

        char *cand = dict[d];
        int ok = 1;

        int newMapC2P[26];
        int newMapP2C[26];
        for (int i = 0; i < 26; i++) {
            newMapC2P[i] = mapC2P[i];
            newMapP2C[i] = mapP2C[i];
        }

        for (int i = 0; i < len; i++) {
            char cc = cipher[i];
            char pc = cand[i];

            if (cc < 'a' || cc > 'z' || pc < 'a' || pc > 'z') {
                ok = 0;
                break;
            }

            int ci = cc - 'a';
            int pi = pc - 'a';

            if (newMapC2P[ci] == -1 && newMapP2C[pi] == -1) {
                newMapC2P[ci] = pi;
                newMapP2C[pi] = ci;
            } else {
                if (newMapC2P[ci] != pi || newMapP2C[pi] != ci) {
                    ok = 0;
                    break;
                }
            }
        }

        if (ok) {
            search(wordIndex + 1, newMapC2P, newMapP2C);
        }
    }
}

/* Comparison function for qsort to sort solutions alphabetically (again, please work. I think qsort hates me or something...)*/

int cmp_string(const void *a, const void *b) {
    const char *sa = (const char *)a;
    const char *sb = (const char *)b;
    return strcmp(sa, sb);
}

/* load dictionary, read input, solve cryptogram, print solutions */
int main(void) {

    load_dictionary();

    /* read the cryptogram line from stdin */
    if (!fgets(cipherLine, sizeof(cipherLine), stdin)) {
        return 0; /* if no input */
    }

    lineLen = (int)strlen(cipherLine);
    if (lineLen > 0 && cipherLine[lineLen - 1] == '\n') {
        cipherLine[lineLen - 1] = '\0';
        lineLen--;
    }

    /* split the cipher text into separate words */
    split_cipher_words();

    int mapC2P[26];
    int mapP2C[26];
    for (int i = 0; i < 26; i++) {
        mapC2P[i] = -1;
        mapP2C[i] = -1;
    }

    /* backtracking. search over all words */
    search(0, mapC2P, mapP2C);

    /* sort the solutions */
    if (solutionCount > 1) {
        qsort(solutions, solutionCount, sizeof(solutions[0]), cmp_string);
    }

    /* print number of decodings */
    printf("%d\n", solutionCount);

    /* print each decoding line */
    for (int i = 0; i < solutionCount; i++) {
        printf("%s\n", solutions[i]);
    }

    return 0;
}