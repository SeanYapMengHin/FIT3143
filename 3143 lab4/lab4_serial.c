#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>

// Function prototype
bool is_prime(int num);

int main(int argc, char** argv) {

    struct timespec start, end, startComp, endComp; 
    double time_taken; 
    int user_input = atoi(argv[1]); // read n from command line 

    clock_gettime(CLOCK_MONOTONIC, &start);
    printf("Commencing prime number search program...\n");
    printf("Commence with input...\n"); // 10000000

    FILE *file = fopen("task1.txt", "w");
    if (file == NULL) {
        perror("Error opening file");
        return 1;
    }

    printf("Reading input complete. Commencing search...\n");
    clock_gettime(CLOCK_MONOTONIC, &startComp);
    int *pArray = (int*)malloc(user_input * sizeof(int));

    // start searching for prime numbers from 2 to user input (non inclusive)
    for (int i = 2; i < user_input; i++){   
        if (is_prime(i)) {   
            pArray[i] = 1;  
        } 
    }

    clock_gettime(CLOCK_MONOTONIC, &endComp); 
    time_taken = (endComp.tv_sec - startComp.tv_sec) * 1e9;
    time_taken = (time_taken + (endComp.tv_nsec - startComp.tv_nsec)) * 1e-9;
    printf("Search complete. Computational time only(s): %lf\n", time_taken); 

    // print to terminal if small number (<1000000)
    if (user_input < 1000000){
        for (int i = 2; i < user_input; i++) {
            if (pArray[i]) {
                printf("%d\n", i);
            }
        }
    }
    // print to file if large number (>=1000000)
    else{
        for (int i = 2; i < user_input; i++) {
            if (pArray[i]) {
                fprintf(file, "%d\n", i);
            }
        }
    }

    fclose(file);
    free(pArray);
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_taken = (end.tv_sec - start.tv_sec) * 1e9;
    time_taken = (time_taken + (end.tv_nsec - start.tv_nsec)) * 1e-9;
    printf("\nOverall time taken (Including read, calculate and write)(s): %lf\n", time_taken);  
    return (0);

}

// Function that returns a boolean corresponding to 
// if a number if prime or not
bool is_prime(int num){
    int sqrt_value = sqrt(num);
    if (num < 2) return false;
    // 2 is prime
    if (num == 2) return true; 
    // even numbers that are not 2 are not prime
    if (num != 2 && num % 2 == 0) return false; 

    // checks all odd numbers with odd factors only
    for (int i = 3; i <= sqrt_value; i += 2) {
        if (num % i == 0) {
            return false; 
        }
    }
    return true;
}

// Enter your num: 1000000
// Computational time only(s): 0.085441

// Overall time taken (Including read, calculate and write)(s): 12.253634