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
    struct timespec start, end, startSerial, endSerial, startComp, endComp, startComm, endComm;
    double total_time, comp_time, comm_time, serial_time;
    int my_rank, p;
    double max_comp, max_comm, total_serial;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    clock_gettime(CLOCK_MONOTONIC, &start);  // global start

    // ---- Serial Section: only root reads input ----
    clock_gettime(CLOCK_MONOTONIC, &startSerial);
    if (my_rank == 0) {
        user_input = atoi(argv[1]); // read n from command line
    }
    clock_gettime(CLOCK_MONOTONIC, &endSerial);

    // ---- Communication Section: broadcast input ----
    clock_gettime(CLOCK_MONOTONIC, &startComm);
    MPI_Bcast(&user_input, 1, MPI_INT, 0, MPI_COMM_WORLD);
    clock_gettime(CLOCK_MONOTONIC, &endComm);

    int *pArray = (int*)calloc(user_input, sizeof(int));

    // ---- Compute Section: round robin assignment ----
    clock_gettime(CLOCK_MONOTONIC, &startComp);
    for (int i = my_rank; i < user_input; i += p) {
        if (is_prime(i)) {
            pArray[i] = 1;
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &endComp);

    // ---- Communication Section: reduce results into root ----
    clock_gettime(CLOCK_MONOTONIC, &startComm);
    int *finalArray = NULL;
    if (my_rank == 0) {
        finalArray = (int*)calloc(user_input, sizeof(int));
    }
    MPI_Reduce(pArray, finalArray, user_input, MPI_INT, MPI_MAX, 0, MPI_COMM_WORLD);
    clock_gettime(CLOCK_MONOTONIC, &endComm);

    // ---- Serial Section: root writes file ----
    if (my_rank == 0){
        clock_gettime(CLOCK_MONOTONIC, &startSerial);
        FILE *output_file = fopen("lab4_core.txt", "w");
        for (int i = 2; i < user_input; i++) {
            if (finalArray[i]) {
                fprintf(output_file, "%d\n", i);
            }
        }
        fclose(output_file);
        free(finalArray);
        clock_gettime(CLOCK_MONOTONIC, &endSerial);
    }

    free(pArray);

    MPI_Barrier(MPI_COMM_WORLD);
    clock_gettime(CLOCK_MONOTONIC, &end);

    // ---- Calculate times per rank ----
    comp_time = (endComp.tv_sec - startComp.tv_sec) * 1e9;
    comp_time = (comp_time + (endComp.tv_nsec - startComp.tv_nsec)) * 1e-9;

    comm_time = (endComm.tv_sec - startComm.tv_sec) * 1e9;
    comm_time = (comm_time + (endComm.tv_nsec - startComm.tv_nsec)) * 1e-9;

    serial_time = (endSerial.tv_sec - startSerial.tv_sec) * 1e9;
    serial_time = (serial_time + (endSerial.tv_nsec - startSerial.tv_nsec)) * 1e-9;

    total_time = (end.tv_sec - start.tv_sec) * 1e9;
    total_time = (total_time + (end.tv_nsec - start.tv_nsec)) * 1e-9;

    printf("Rank %d -> Parallel Compute: %lf s, Comm (fabric): %lf s, Serial: %lf s\n",
           my_rank, comp_time, comm_time, serial_time);

    // ---- Collect global maximums ----
    MPI_Reduce(&comp_time, &max_comp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&comm_time, &max_comm, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&serial_time, &total_serial, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (my_rank == 0){
        printf("==== Final Times ====\n");
        printf("Parallel Compute Time (rp): %lf s\n", max_comp);
        printf("Fabric Time (Kn(p)): %lf s\n", max_comm);
        printf("Serial Compute Time (rs): %lf s\n", total_serial);
        printf("Total Time (overall): %lf s\n", total_time);
    }

    MPI_Finalize();
    return 0;
}
