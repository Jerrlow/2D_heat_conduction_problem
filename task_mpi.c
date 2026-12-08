
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define N 7000
#define STEPS 100
#define ALPHA 0.01

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int base_rows = N / size;
    int rem = N % size;
    int local_rows = base_rows + (rank < rem ? 1 : 0);
    int total_rows = local_rows + 2;

    double *u = (double*)calloc(total_rows * N, sizeof(double));
    double *u_new = (double*)calloc(total_rows * N, sizeof(double));

    for (int i = 1; i <= local_rows; i++) u[i*N + 0] = 100.0;

    int up = rank - 1, down = rank + 1;
    if (up < 0) up = MPI_PROC_NULL;
    if (down >= size) down = MPI_PROC_NULL;

    MPI_Request reqs[4];
    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    for (int step = 0; step < STEPS; step++) {
        MPI_Isend(&u[1*N], N, MPI_DOUBLE, up, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(&u[0], N, MPI_DOUBLE, up, 1, MPI_COMM_WORLD, &reqs[1]);
        MPI_Isend(&u[local_rows*N], N, MPI_DOUBLE, down, 1, MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(&u[(local_rows+1)*N], N, MPI_DOUBLE, down, 0, MPI_COMM_WORLD, &reqs[3]);
        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);

        double dx2 = 1.0 / (N * N);
        double dt = ALPHA * dx2 / 4.0;

        for (int i = 1; i <= local_rows; i++)
            for (int j = 1; j < N - 1; j++)
                u_new[i*N + j] = u[i*N + j] + dt * (
                    (u[(i-1)*N + j] - 2.0*u[i*N + j] + u[(i+1)*N + j]) / dx2 +
                    (u[i*N + (j-1)] - 2.0*u[i*N + j] + u[i*N + (j+1)]) / dx2
                );

        for (int i = 1; i <= local_rows; i++)
            for (int j = 1; j < N - 1; j++)
                u[i*N + j] = u_new[i*N + j];
    }

    double end_time = MPI_Wtime();
    double local_sum = 0.0;
    for (int i = 1; i <= local_rows; i++)
        for (int j = 0; j < N; j++) local_sum += u[i*N + j];

    double global_sum = 0.0;
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        FILE *f = fopen("mpi_sum.txt", "w");
        fprintf(f, "%.10f\n", global_sum);
        fclose(f);
        printf("MPI,%d,%.6f,%.10f\n", size, end_time - start_time, global_sum);
    }

    free(u); free(u_new);
    MPI_Finalize();
    return 0;
}

