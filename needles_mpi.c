
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <mpi.h>
#include <omp.h>

#define DEFAULT_N 10000000LL
#define PI_REF 3.14159265358979323846

/* Tiempo de CPU del proceso */
static double cpu_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char *argv[]) {

    /* Inicializacion de MPI */
    MPI_Init(&argc, &argv);

    int rank, size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Parametros */
    long long n = DEFAULT_N;
    unsigned int seed_base = 12345;
    int csv = 0;
    int threads = 0;

    if (argc > 1) n = atoll(argv[1]);
    if (argc > 2) seed_base = (unsigned int)atol(argv[2]);
    if (argc > 3) csv = atoi(argv[3]);
    if (argc > 4) threads = atoi(argv[4]);

    if (n <= 0 || threads < 0) {
        if (rank == 0) {
            fprintf(stderr, "Error: N debe ser mayor que cero y "
                            "los hilos no pueden ser negativos.\n");
        }
        MPI_Finalize();
        return 1;
    }

    /* Configuracion de OpenMP */
    if (threads > 0) {
        omp_set_num_threads(threads);
    }

    int num_threads = omp_get_max_threads();

    /*
       Distribucion estatica de iteraciones entre procesos MPI.
       Se reparte el residuo para que la suma sea exactamente N.
    */
    long long n_local = n / size;

    if (rank < n % size) {
        n_local++;
    }

    /* Contador local de cruces */
    long long cruces_locales = 0;

    /*
       Sincronizacion antes de iniciar la medicion.
    */
    MPI_Barrier(MPI_COMM_WORLD);

    double cpu_inicio = cpu_now();
    double wall_inicio = MPI_Wtime();

    /*
       Paralelismo OpenMP:
       Cada hilo utiliza su propia semilla y acumula sus cruces
       mediante reduction.
    */
    #pragma omp parallel reduction(+:cruces_locales)
    {
        int tid = omp_get_thread_num();

        /*
           Semilla independiente por proceso y por hilo.
           Evita que los hilos repitan la misma secuencia.
        */
        unsigned int seed_thread =
            seed_base ^
            ((unsigned int)(rank + 1) * 0x9E3779B9u) ^
            ((unsigned int)(tid + 1) * 0x85EBCA6Bu);

        if (seed_thread == 0) {
            seed_thread = 1;
        }

        const double inv = 1.0 / ((double)RAND_MAX + 1.0);

        /*
           Distribucion estatica del trabajo entre hilos.
        */
        #pragma omp for schedule(static)
        for (long long i = 0; i < n_local; i++) {

            double x = 0.5 * rand_r(&seed_thread) * inv;

            double theta =
                (3.14159265358979323846 / 2.0) *
                rand_r(&seed_thread) * inv;

            if (x <= 0.5 * sin(theta)) {
                cruces_locales++;
            }
        }
    }

    double wall_fin = MPI_Wtime();
    double cpu_fin = cpu_now();

    double t_cpu_local = cpu_fin - cpu_inicio;
    double t_pared_local = wall_fin - wall_inicio;

    /*
       Reduccion MPI:
       Suma todos los cruces de los procesos.
       El resultado final queda en rank 0.
    */
    long long cruces_globales = 0;

    MPI_Reduce(
        &cruces_locales,
        &cruces_globales,
        1,
        MPI_LONG_LONG_INT,
        MPI_SUM,
        0,
        MPI_COMM_WORLD
    );

    /*
       El tiempo total se determina por el proceso mas lento.
    */
    double t_cpu_max = 0.0;
    double t_pared_max = 0.0;

    MPI_Reduce(
        &t_cpu_local,
        &t_cpu_max,
        1,
        MPI_DOUBLE,
        MPI_MAX,
        0,
        MPI_COMM_WORLD
    );

    MPI_Reduce(
        &t_pared_local,
        &t_pared_max,
        1,
        MPI_DOUBLE,
        MPI_MAX,
        0,
        MPI_COMM_WORLD
    );

    /*
       Presentacion de resultados:
       Solamente rank 0 imprime la salida.
    */
    if (rank == 0) {

        double pi = (cruces_globales > 0)
            ? 2.0 * (double)n / (double)cruces_globales
            : 0.0;

        double error = fabs(pi - PI_REF);

        if (csv) {

            printf("needles_mpi_omp,%lld,%d,%d,%u,%lld,"
                   "%.12f,%.12e,%.6f,%.6f\n",
                   n, size, num_threads, seed_base,
                   cruces_globales, pi, error,
                   t_cpu_max, t_pared_max);

        } else {

            printf("\n========== NEEDLES MPI + OPENMP ==========\n");

            printf("Muestras totales       : %lld\n", n);
            printf("Procesos MPI           : %d\n", size);
            printf("Hilos OpenMP/proceso   : %d\n", num_threads);
            printf("Total hilos potenciales: %d\n",
                   size * num_threads);

            printf("Semilla base           : %u\n", seed_base);

            printf("Cruces                 : %lld\n",
                   cruces_globales);

            printf("No cruces              : %lld\n",
                   n - cruces_globales);

            printf("PI aproximado          : %.12f\n", pi);
            printf("Error absoluto         : %.12e\n", error);

            printf("Tiempo CPU maximo      : %.6f s\n",
                   t_cpu_max);

            printf("Tiempo pared maximo    : %.6f s\n",
                   t_pared_max);

            printf("==========================================\n");
        }
    }

    MPI_Finalize();

    return 0;
}
