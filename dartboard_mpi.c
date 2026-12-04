#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>
#define PI_REF 3.14159265358979323846
int main(int argc, char *argv[]) {
    int rank, size;
    long n = 100000000L;
    unsigned int semilla = 12345;
    int csv = 0;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (argc > 1) n = atol(argv[1]);
    if (argc > 2) semilla = (unsigned int)atol(argv[2]);
    if (argc > 3) csv = atoi(argv[3]);
    long base = n / size, resto = n % size;
    long mios = base + (rank < resto ? 1 : 0);
    unsigned int seed = semilla + 7919u * (unsigned int)rank;
    const double inv = 1.0 / ((double)RAND_MAX + 1.0);
    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();
    long aciertos_loc = 0;
    for (long i = 0; i < mios; i++) {
        double x = rand_r(&seed) * inv;
        double y = rand_r(&seed) * inv;
        if (x * x + y * y <= 1.0) aciertos_loc++;
    }
    double t_calc_loc = MPI_Wtime() - t0;
    long aciertos = 0;
    MPI_Reduce(&aciertos_loc, &aciertos, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    double t_total_loc = MPI_Wtime() - t0;
    double t_calc_max, t_total_max;
    MPI_Reduce(&t_calc_loc, &t_calc_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&t_total_loc, &t_total_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        double pi = 4.0 * (double)aciertos / (double)n;
        double error = fabs(pi - PI_REF);
        if (csv) {
            printf("dartboard_mpi,%ld,%d,%u,%ld,%.12f,%.12e,%.6f,%.6f\n",
                   n, size, semilla, aciertos, pi, error, t_calc_max, t_total_max);
        } else {
            printf("\n===== DARTBOARD MPI =====\n");
            printf("Procesos       : %d\n", size);
            printf("Muestras       : %ld\n", n);
            printf("Aciertos       : %ld\n", aciertos);
            printf("PI aproximado  : %.12f\n", pi);
            printf("Error absoluto : %.12e\n", error);
            printf("Tiempo calculo : %.6f s\n", t_calc_max);
            printf("Tiempo total   : %.6f s\n", t_total_max);
        }
    }
    MPI_Finalize();
    return 0;
}
