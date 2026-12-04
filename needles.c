#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define DEFAULT_N 10000000L
#define PI_REF 3.14159265358979323846

static double cpu_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static double wall_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char *argv[]) {
    long n = DEFAULT_N;
    unsigned int seed = 12345;
    int csv = 0;

    if (argc > 1) n = atol(argv[1]);
    if (argc > 2) seed = (unsigned int)atol(argv[2]);
    if (argc > 3) csv = atoi(argv[3]);   /* 1 = salida CSV */

    if (n <= 0) {
        fprintf(stderr, "Error: N debe ser mayor que cero.\n");
        return 1;
    }

    long cruces = 0;
    const double inv = 1.0 / ((double)RAND_MAX + 1.0);

    double c0 = cpu_now();
    double w0 = wall_now();

    for (long i = 0; i < n; i++) {
        double x     = 0.5 * rand_r(&seed) * inv;
        double theta = (M_PI / 2.0) * rand_r(&seed) * inv;
        if (x <= 0.5 * sin(theta)) cruces++;
    }

    double t_cpu   = cpu_now() - c0;
    double t_pared = wall_now() - w0;

    double pi = (cruces > 0) ? 2.0 * (double)n / (double)cruces : 0.0;
    double error = fabs(pi - PI_REF);

    if (csv) {
        /* algoritmo,N,P,seed,cruces,pi,error,t_cpu,t_pared */
        printf("needles_serial,%ld,1,%u,%ld,%.12f,%.12e,%.6f,%.6f\n",
               n, seed, cruces, pi, error, t_cpu, t_pared);
    } else {
        printf("\n========== NEEDLES SECUENCIAL ==========\n");
        printf("Muestras        : %ld\n", n);
        printf("Cruces          : %ld\n", cruces);
        printf("No cruces       : %ld\n", n - cruces);
        printf("PI aproximado   : %.12f\n", pi);
        printf("Error absoluto  : %.12e\n", error);
        printf("Tiempo CPU      : %.6f s\n", t_cpu);
        printf("Tiempo pared    : %.6f s\n", t_pared);
        printf("========================================\n");
    }
    return 0;
}