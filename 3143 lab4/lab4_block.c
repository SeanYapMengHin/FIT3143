#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <mpi.h>
#include <time.h>

// Function that returns a boolean if a number is prime or not
bool is_prime(int num) {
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

int main(int argc, char** argv){
    int user_input; 
    struct timespec start, end, startComp, endComp, startComm, endComm;
    double total_time, comp_time, comm_time;
    int my_rank, p;
    double max_comp, max_comm;

    MPI_Status status;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);
    
    clock_gettime(CLOCK_MONOTONIC, &start);  // global start

    if (my_rank == 0) {
        user_input = atoi(argv[1]); // read n from command line
    } 

    // Start comm timing for broadcast
    clock_gettime(CLOCK_MONOTONIC, &startComm);
    MPI_Bcast(&user_input, 1, MPI_INT, 0, MPI_COMM_WORLD);
    clock_gettime(CLOCK_MONOTONIC, &endComm);

    int *pArray = (int*)calloc(user_input, sizeof(int)); // safer than malloc

    // Partitioning 
    int elementsPerProcess = user_input / p;
    int remainingElements = user_input % p;
    int startIndex = my_rank * elementsPerProcess;
    int endIndex = startIndex + elementsPerProcess;
    if (my_rank == p - 1) {
        endIndex += remainingElements;
    }

    // Compute timing
    clock_gettime(CLOCK_MONOTONIC, &startComp);
    for (int i = startIndex; i < endIndex; i++) {
        if (is_prime(i)) {
            pArray[i] = 1;
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &endComp);

    // Send/Recv timing
    clock_gettime(CLOCK_MONOTONIC, &startComm);
    if(my_rank == 0){
        int offset = elementsPerProcess;
        for(int i = 1; i < p; i++){
            int count = (i == p - 1) ? elementsPerProcess + remainingElements : elementsPerProcess;
            MPI_Recv(&pArray[i * elementsPerProcess], count, MPI_INT, i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    } else {
        MPI_Send(&pArray[startIndex], endIndex - startIndex, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }
    clock_gettime(CLOCK_MONOTONIC, &endComm);

    // Root writes results
    if (my_rank == 0){
        FILE *output_file = fopen("lab4_block.txt", "w");
        for (int i = 2; i < user_input; i++) {
            if (pArray[i]) {
                fprintf(output_file, "%d\n", i);
            }
        }
        fclose(output_file);
    }

    free(pArray);

    MPI_Barrier(MPI_COMM_WORLD);
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Calculate times
    comp_time = (endComp.tv_sec - startComp.tv_sec) * 1e9;
    comp_time = (comp_time + (endComp.tv_nsec - startComp.tv_nsec)) * 1e-9;

    comm_time = (endComm.tv_sec - startComm.tv_sec) * 1e9;
    comm_time = (comm_time + (endComm.tv_nsec - startComm.tv_nsec)) * 1e-9;

    total_time = (end.tv_sec - start.tv_sec) * 1e9;
    total_time = (total_time + (end.tv_nsec - start.tv_nsec)) * 1e-9;

    printf("Rank %d -> Parallel Compute: %lf s, Comm (fabric): %lf s, Serial: %lf s\n",
           my_rank, comp_time, comm_time, total_time - comp_time - comm_time);

    MPI_Reduce(&comp_time, &max_comp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&comm_time, &max_comm, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (my_rank == 0){
        double serial_time = total_time - max_comp - max_comm;
        printf("==== Final Times ====\n");
        printf("Parallel Compute Time (rp): %lf s\n", max_comp);
        printf("Fabric Time (Kn(p)): %lf s\n", max_comm);
        printf("Serial Compute Time (rs): %lf s\n", serial_time);
        printf("Total Time (overall): %lf s\n", total_time);
    }

    MPI_Finalize();
    return 0;
}
