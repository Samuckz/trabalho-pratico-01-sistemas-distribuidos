# Como rodar o projeto

## ⚙️ Dependências

```bash
pip install pandas matplotlib
```

## Parte 1 - Pipes

```bash
# Compilar
gcc -O2 -o pipes pipes.c -lm

# Executar (verboso)
./pipes <quantidade>

# Executar (silencioso)
./pipes <quantidade> -q

# Benchmark (Execução realizada no trabalho)
chmod +x benchmark_pipes.sh
./benchmark_pipes.sh

# Gráficos
python3 plot_pipes.py results_pipes.csv
```

## Parte 2 - Semáforos

```bash
# Compilar
gcc -O2 -o semaphores semaphores.c -pthread -lm

# Executar
./semaphores <N> <Np> <Nc>

# Executar (silencioso)
./semaphores <N> <Np> <Nc> -q

# Executar (com log de ocupação do buffer)
./semaphores <N> <Np> <Nc> -q -log

# Benchmark (Execução realizada no trabalho)
chmod +x benchmark_semaphores.sh
./benchmark_semaphores.sh

# Logs de ocupação
chmod +x generate_occupancy_logs.sh
./generate_occupancy_logs.sh

# Gráficos
python3 plot_semaphores.py results_semaphores.csv occupancy_logs/
```
