#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int step = 0; step < STEPS; step++) {
        for (int i = 1; i < N - 1; i++) {
            for (int j = 1; j < N - 1; j++) {
                u_new[i*N + j] = u[i*N + j] + dt * (
                    (u[(i-1)*N + j] - 2.0*u[i*N + j] + u[(i+1)*N + j]) / dx2 +
                    (u[i*N + (j-1)] - 2.0*u[i*N + j] + u[i*N + (j+1)]) / dx2
                );
            }
        }
        for (int i = 1; i < N - 1; i++) {
            for (int j = 1; j < N - 1; j++) {
                u[i*N + j] = u_new[i*N + j];
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_spent = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    double sum = 0.0;
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            sum += u[i*N + j];
        }
    }

    // Сохраняем сумму для теста на корректность
    FILE *f = fopen("reference_sum.txt", "w");
    fprintf(f, "%.10f\n", sum);
    fclose(f);

    // Выводим в формате CSV: Method,Threads,Time,Checksum
    // Для последовательной версии потоков всегда 1
    printf("seq,1,%.6f,%.10f\n", time_spent, sum);

    free(u);
    free(u_new);
    return 0;
}