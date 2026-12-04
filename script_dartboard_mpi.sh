
#!/bin/bash

set -euo pipefail

# ==========================================
# CONFIGURACION GENERAL
# ==========================================

BIN=./dartboard_mpi_omp
OUT_DIR=./resultados_dartboard_mediana
MPIRUN=/home/cluser/mpi-env/bin/mpirun

REPS=10
THREADS=4

SIZES=(5000000 10000000 20000000 35000000 50000000)
PROCESOS=(2 4 8 16 32)

export LC_ALL=C

# ==========================================
# VALIDACIONES
# ==========================================

if [[ ! -x "$BIN" ]]; then
    echo "ERROR: No se encuentra el ejecutable $BIN"
    echo "Compila primero el programa MPI."
    exit 1
fi

if [[ ! -x "$MPIRUN" ]]; then
    echo "ERROR: mpirun no está disponible en $MPIRUN."
    exit 1
fi

mkdir -p "$OUT_DIR"

TMP=""
trap '[[ -z "$TMP" ]] || rm -f "$TMP"' EXIT

# ==========================================
# FUNCION PARA CALCULAR MEDIANAS
# ==========================================

calcular_mediana() {
    local archivo="$1"
    local n="$2"

    awk -F, -v n="$n" '

    {
        aciertos[NR] = $1
        pi[NR] = $2
        cpu[NR] = $3
    }

    function mediana(a, cantidad, i, j, temp) {

        for (i = 1; i <= cantidad; i++) {
            for (j = i + 1; j <= cantidad; j++) {

                if (a[i] > a[j]) {
                    temp = a[i]
                    a[i] = a[j]
                    a[j] = temp
                }
            }
        }

        if (cantidad % 2 == 1) {
            return a[(cantidad + 1) / 2]
        }

        return (a[cantidad / 2] + a[cantidad / 2 + 1]) / 2
    }

    END {

        if (NR != 10) {
            print "ERROR: Se esperaban 10 repeticiones." > "/dev/stderr"
            exit 1
        }

        printf "%d,%.0f,%.12f,%.6f\n", \
            n, \
            mediana(aciertos, NR), \
            mediana(pi, NR), \
            mediana(cpu, NR)
    }

    ' "$archivo"
}

# ==========================================
# EXPERIMENTOS
# ==========================================

for P in "${PROCESOS[@]}"; do

    OUT="$OUT_DIR/dartboard_mpi_${P}_procesos_mediana.csv"

    echo
    echo "=========================================="
    echo " EJECUTANDO CON $P PROCESOS MPI"
    echo "=========================================="

    echo "Muestra,Aciertos,PI,Tiempo_CPU(s)" > "$OUT"

    for N in "${SIZES[@]}"; do

        echo
        echo "------------------------------------------"
        echo "N = $N | MPI = $P | OpenMP = $THREADS"
        echo "------------------------------------------"

        TMP=$(mktemp)

        for r in $(seq 1 "$REPS"); do

            echo "Repeticion $r de $REPS..."

            if ! line=$("$MPIRUN" -np "$P" \
                "$BIN" "$N" "$r" 1 "$THREADS"); then

                echo "ERROR ejecutando N=$N, P=$P, repeticion=$r"
                exit 1
            fi

            # Extraer únicamente los resultados de la ejecución.
            if ! valores=$(printf '%s\n' "$line" | awk -F, \
                -v n="$N" \
                -v p="$P" \
                -v th="$THREADS" \
                -v rep="$r" '

                NF == 10 && $2 == n && $3 == p &&
                $4 == th && $5 == rep {
                    print $6 "," $7 "," $9
                    encontrado = 1
                }

                END {
                    if (!encontrado) exit 1
                }
            '); then

                echo "ERROR: No se pudo interpretar la salida."
                echo "Salida recibida: $line"
                exit 1
            fi

            echo "$valores" >> "$TMP"

        done

        # Calcular las medianas de las 10 repeticiones.
        calcular_mediana "$TMP" "$N" >> "$OUT"

        rm -f "$TMP"
        TMP=""

        echo "Medianas calculadas para N=$N"

    done

    echo
    echo "CSV generado: $OUT"

done

echo
echo "=========================================="
echo " TODOS LOS EXPERIMENTOS HAN FINALIZADO"
echo "=========================================="

echo
echo "Archivos generados:"

ls -lh "$OUT_DIR"/*.csv
