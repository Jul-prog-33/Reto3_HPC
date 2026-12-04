
#!/bin/bash
BIN=./dartboard_serial
OUT=./dartboard_serial_resultados.csv
REPS=10

echo "algoritmo,N,P,seed,aciertos,pi,error,t_cpu,t_pared" > "$OUT"

for N in 5000000 10000000 20000000 35000000 50000000; do
    echo "=== N = $N ==="
    printf "%-4s %-12s %-14s %s\n" "Rep" "Aciertos" "PI" "Tiempo_CPU(s)"
    for r in $(seq 1 $REPS); do
        line=$("$BIN" "$N" "$r" 1)
        echo "$line" >> "$OUT"
        echo "$line" | awk -F, -v r="$r" \
            '{printf "%-4d %-12d %-14.8f %.6f\n", r, $5, $6, $8}'
    done
    echo
done
