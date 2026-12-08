#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define N 7000
#define STEPS 100
#define ALPHA 0.01

int main() {
    double *u = (double*)calloc(N * N, sizeof(double));
    double *u_new = (double*)calloc(N * N, sizeof(double));

    for (int i = 0; i < N; i++) {
        u[i*N + 0] = 100.0;
    }

    double dx2 = 1.0 / (N * N);
    double dt = ALPHA * dx2 / 4.0;
    int num_threads = omp_get_max_threads();
    double start_time = omp_get_wtime();

    #pragma omp parallel
    {
        for (int step = 0; step < STEPS; step++) {
            #pragma omp for
            for (int i = 1; i < N - 1; i++) {
                for (int j = 1; j < N - 1; j++) {
                    u_new[i*N + j] = u[i*N + j] + dt * (
                        (u[(i-1)*N + j] - 2.0*u[i*N + j] + u[(i+1)*N + j]) / dx2 +
                        (u[i*N + (j-1)] - 2.0*u[i*N + j] + u[i*N + (j+1)]) / dx2
                    );
                }
            }

            #pragma omp for
            for (int i = 1; i < N - 1; i++) {
                for (int j = 1; j < N - 1; j++) {
                    u[i*N + j] = u_new[i*N + j];
                }
            }
        }
    }

    double end_time = omp_get_wtime();

    double sum = 0.0;
    #pragma omp parallel for reduction(+:sum)
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            sum += u[i*N + j];
        }
    }

    FILE *f = fopen("omp_sum.txt", "w");
    fprintf(f, "%.10f\n", sum);
    fclose(f);

    #pragma omp parallel
    {
        #pragma omp master
        {
            printf("OpenMP,%d,%.6f,%.10f\n", num_threads, end_time - start_time, sum);
        }
    }
