#!/usr/bin/env bash
#
# benchmark_pipes.sh — Executa o programa de pipes várias vezes
#                      e coleta métricas em CSV
#
# Uso: ./benchmark_pipes.sh
#

EXEC="./pipes"
RUNS=10
COUNTS=(100 500 1000 5000 10000)
OUTPUT_CSV="results_pipes.csv"

# Compila
echo "[*] Compilando..."
gcc -O2 -o pipes pipes.c -lm
if [ $? -ne 0 ]; then
   echo "[ERRO] Falha na compilacao."
   exit 1
fi

# Cabeçalho CSV
echo "count,run,prod_time,global_time,consumed,primes,consumer_time,throughput" \
   > "$OUTPUT_CSV"

for COUNT in "${COUNTS[@]}"; do
   echo "[*] Testando com count = $COUNT ($RUNS execucoes)..."

   for RUN in $(seq 1 $RUNS); do
       # Executa em modo silencioso, captura stderr
       STDERR=$($EXEC "$COUNT" -q 2>&1 >/dev/null)

       # Extrai linhas CSV
       CSV_GLOBAL=$(echo "$STDERR"  | grep "^CSV_GLOBAL:"  | sed 's/CSV_GLOBAL: //')
       CSV_CONSUMER=$(echo "$STDERR" | grep "^CSV_CONSUMER:" | sed 's/CSV_CONSUMER: //')

       # Parseia campos
       PROD_TIME=$(echo "$CSV_GLOBAL"   | cut -d',' -f2)
       GLOBAL_TIME=$(echo "$CSV_GLOBAL" | cut -d',' -f3)
       CONSUMED=$(echo "$CSV_CONSUMER"  | cut -d',' -f1)
       PRIMES=$(echo "$CSV_CONSUMER"    | cut -d',' -f2)
       CONS_TIME=$(echo "$CSV_CONSUMER" | cut -d',' -f3)
       THROUGHPUT=$(echo "$CSV_CONSUMER" | cut -d',' -f4)

       echo "$COUNT,$RUN,$PROD_TIME,$GLOBAL_TIME,$CONSUMED,$PRIMES,$CONS_TIME,$THROUGHPUT" \
           >> "$OUTPUT_CSV"
   done
done

echo ""
echo "[*] Resultados salvos em: $OUTPUT_CSV"
echo ""

# Resumo: média por count
echo "========== RESUMO (medias) =========="
echo "Count | Tempo Global Medio (s) | Vazao Media (nums/s)"
echo "------+------------------------+---------------------"

for COUNT in "${COUNTS[@]}"; do
   AVG=$(awk -F',' -v c="$COUNT" '
       $1 == c { sum += $4; n++ }
       END { if (n > 0) printf "%.6f", sum/n; else print "N/A" }
   ' "$OUTPUT_CSV")

   THR=$(awk -F',' -v c="$COUNT" '
       $1 == c { sum += $8; n++ }
       END { if (n > 0) printf "%.2f", sum/n; else print "N/A" }
   ' "$OUTPUT_CSV")

   printf "%5s | %22s | %s\n" "$COUNT" "$AVG" "$THR"
done

echo "====================================="