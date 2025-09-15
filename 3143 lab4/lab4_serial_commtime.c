#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>
#include <mpi.h>
#include <string.h>
#include <unistd.h>

#define PACK_BUFFER_SIZE 64

// Function prototype
bool is_prime(int num);

int main(int argc, char** argv) {

    struct timespec startFabric, endFabric, startComp, endComp; 
    double time_taken; 
    int my_rank, p, position = 0;
    char buffer[PACK_BUFFER_SIZE] = {0};
    int buf_size;
    int user_input;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (my_rank == 0) {
        user_input = atoi(argv[1]); // read n from command line

        clock_gettime(CLOCK_MONOTONIC, &startFabric);
        MPI_Pack(&startFabric.tv_sec, 1, MPI_LONG_LONG, buffer, PACK_BUFFER_SIZE, &position, MPI_COMM_WORLD);
        MPI_Pack(&startFabric.tv_nsec, 1, MPI_LONG_LONG, buffer, PACK_BUFFER_SIZE, &position, MPI_COMM_WORLD);
        MPI_Pack(&user_input, 1, MPI_INT, buffer, PACK_BUFFER_SIZE, &position, MPI_COMM_WORLD);

        MPI_Send(buffer, position, MPI_PACKED, 1, 0, MPI_COMM_WORLD);
        printf("Process %d sent N=%d\n", my_rank, user_input);
        
        // when root receives the computed array
        position = 0;

        MPI_Recv(buffer, PACK_BUFFER_SIZE, MPI_PACKED, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Unpack(buffer, PACK_BUFFER_SIZE, &position, &startComp.tv_sec, 1, MPI_LONG_LONG, MPI_COMM_WORLD);
        MPI_Unpack(buffer, PACK_BUFFER_SIZE, &position, &startComp.tv_nsec, 1, MPI_LONG_LONG, MPI_COMM_WORLD);
        
        int *recvArray = malloc(user_input * sizeof(int));
        MPI_Recv(recvArray, user_input, MPI_INT, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        clock_gettime(CLOCK_MONOTONIC, &endComp);

        time_taken = (endComp.tv_sec - startComp.tv_sec) * 1e9;
        time_taken = (time_taken + (endComp.tv_nsec - startComp.tv_nsec)) * 1e-9;
        printf("Process %d received primes array.\n Fabric time to send array: %lf s\n", my_rank, time_taken);
        free(recvArray);

    } else if (my_rank == 1) {
        position = 0; // reset before unpack
        MPI_Recv(buffer, PACK_BUFFER_SIZE, MPI_PACKED, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        MPI_Unpack(buffer, PACK_BUFFER_SIZE, &position, &startFabric.tv_sec, 1, MPI_LONG_LONG, MPI_COMM_WORLD);
        MPI_Unpack(buffer, PACK_BUFFER_SIZE, &position, &startFabric.tv_nsec, 1, MPI_LONG_LONG, MPI_COMM_WORLD);
        MPI_Unpack(buffer, PACK_BUFFER_SIZE, &position, &user_input, 1, MPI_INT, MPI_COMM_WORLD);

        clock_gettime(CLOCK_MONOTONIC, &endFabric); 
        time_taken = (endFabric.tv_sec - startFabric.tv_sec) * 1e9;
        time_taken = (time_taken + (endFabric.tv_nsec - startFabric.tv_nsec)) * 1e-9;

        
        printf("Process %d received N=%d\n", my_rank, user_input);
        printf("Fabric time to send data: %lf s\n", time_taken); 

        // ---- computation ----
        int *pArray = malloc(user_input * sizeof(int)); // ensures array starts at 0
        for (int i = 2; i < user_input; i++) {
            if (is_prime(i)) {
                pArray[i] = 1;
            }
        }

        position = 0;
        printf("Process %d sending primes array back to root\n", my_rank);
        clock_gettime(CLOCK_MONOTONIC, &startComp);
        MPI_Pack(&startComp.tv_sec, 1, MPI_LONG_LONG, buffer, PACK_BUFFER_SIZE, &position, MPI_COMM_WORLD);
        MPI_Pack(&startComp.tv_nsec, 1, MPI_LONG_LONG, buffer, PACK_BUFFER_SIZE, &position, MPI_COMM_WORLD);
  
        MPI_Send(buffer, position, MPI_PACKED, 0, 0, MPI_COMM_WORLD);
        MPI_Send(pArray, user_input, MPI_INT, 0, 0, MPI_COMM_WORLD);
        fflush(stdout);

        // write results
        FILE *file = fopen("task_mpi.txt", "w");
        for (int i = 2; i < user_input; i++) {
            if (pArray[i]) fprintf(file, "%d\n", i);
        }
        fclose(file);
        free(pArray);
    }

    MPI_Finalize();
    return 0;
}

bool is_prime(int num){
    int sqrt_value = sqrt(num);
    if (num < 2) return false;
    if (num == 2) return true; 
    if (num % 2 == 0) return false; 

    for (int i = 3; i <= sqrt_value; i += 2) {
        if (num % i == 0) {
            return false; 
        }
    }
    return true;
}
