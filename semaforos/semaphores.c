/*
* Sistemas Distribuídos - CEFET-MG
* TP1 - Parte 3: Produtor-Consumidor com Semáforos
*
* Compilar: gcc -O2 -o semaphores semaphores.c -pthread -lm
* Executar: ./semaphores <N> <Np> <Nc> [-q] [-log]
*   N   : tamanho do buffer compartilhado
*   Np  : número de threads produtoras
*   Nc  : número de threads consumidoras
*   -q  : modo silencioso (sem print por número)
*   -log: salva log de ocupação do buffer em arquivo CSV
*
* O programa encerra após consumir M = 100.000 números.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdatomic.h>

/* ------------------------------------------------------------------ */
/* Constantes                                                          */
/* ------------------------------------------------------------------ */
#define M 100000          /* total de números a consumir               */
#define MAX_VAL 10000000  /* valor máximo gerado: 10^7                 */

/* ------------------------------------------------------------------ */
/* Buffer circular compartilhado                                       */
/* ------------------------------------------------------------------ */
typedef struct {
   int *data;
   int  size;
   int  in;              /* índice de escrita (produtor)              */
   int  out;             /* índice de leitura (consumidor)            */
} CircularBuffer;

static CircularBuffer cb;

/* ------------------------------------------------------------------ */
/* Semáforos                                                            */
/* ------------------------------------------------------------------ */
static sem_t sem_empty;   /* conta posições livres  (init = N)        */
static sem_t sem_full;    /* conta posições ocupadas (init = 0)       */
static sem_t sem_mutex;   /* exclusão mútua         (init = 1)       */

/* ------------------------------------------------------------------ */
/* Estado global compartilhado                                         */
/* ------------------------------------------------------------------ */
static atomic_int total_consumed = 0;
static atomic_int done           = 0;  /* flag de término             */

static int Np, Nc;       /* número de produtores / consumidores       */
static int quiet   = 0;
static int do_log  = 0;

/* ------------------------------------------------------------------ */
/* Log de ocupação do buffer                                           */
/* ------------------------------------------------------------------ */
static int *occ_log      = NULL;  /* vetor de ocupação (proteg. mutex)*/
static int  occ_idx      = 0;    /* próximo índice do log             */
static int  occ_current  = 0;    /* ocupação atual do buffer          */
static int  occ_max_size = 0;

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */
static double now_sec(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return ts.tv_sec + ts.tv_nsec / 1.0e9;
}

static int is_prime(int n)
{
   if (n < 2)            return 0;
   if (n == 2 || n == 3) return 1;
   if (n % 2 == 0 || n % 3 == 0) return 0;
   for (long i = 5; i * i <= (long)n; i += 6) {
       if (n % i == 0 || n % (i + 2) == 0)
           return 0;
   }
   return 1;
}

/* Acorda todas as threads potencialmente bloqueadas nos semáforos */
static void signal_done(void)
{
   atomic_store(&done, 1);
   for (int i = 0; i < Np + Nc + 2; i++) {
       sem_post(&sem_empty);
       sem_post(&sem_full);
   }
}

/* ------------------------------------------------------------------ */
/* Thread Produtora                                                    */
/* ------------------------------------------------------------------ */
static void *producer_func(void *arg)
{
   /* Seed única por thread (evita sequências repetidas) */
   unsigned int seed = (unsigned int)(time(NULL))
                     ^ (unsigned int)((long)arg * 7919)
                     ^ (unsigned int)((long)pthread_self());

   while (!atomic_load(&done)) {
       sem_wait(&sem_empty);
       if (atomic_load(&done)) break;

       sem_wait(&sem_mutex);
       if (atomic_load(&done)) {
           sem_post(&sem_mutex);
           break;
       }

       /* Produz item aleatório em [1, 10^7] */
       int item = (rand_r(&seed) % MAX_VAL) + 1;
       cb.data[cb.in] = item;
       cb.in = (cb.in + 1) % cb.size;
       occ_current++;

       /* Registra ocupação */
       if (do_log && occ_idx < occ_max_size)
           occ_log[occ_idx++] = occ_current;

       sem_post(&sem_mutex);
       sem_post(&sem_full);
   }
   return NULL;
}

/* ------------------------------------------------------------------ */
/* Thread Consumidora                                                  */
/* ------------------------------------------------------------------ */
static void *consumer_func(void *arg)
{
   int id = (int)(long)arg;

   while (!atomic_load(&done)) {
       sem_wait(&sem_full);
       if (atomic_load(&done)) break;

       sem_wait(&sem_mutex);
       if (atomic_load(&done)) {
           sem_post(&sem_mutex);
           break;
       }

       /* Verifica se já atingimos M consumidos */
       if (atomic_load(&total_consumed) >= M) {
           sem_post(&sem_mutex);
           signal_done();
           break;
       }

       /* Consome item */
       int item = cb.data[cb.out];
       cb.out = (cb.out + 1) % cb.size;
       atomic_fetch_add(&total_consumed, 1);
       occ_current--;

       /* Registra ocupação */
       if (do_log && occ_idx < occ_max_size)
           occ_log[occ_idx++] = occ_current;

       sem_post(&sem_mutex);
       sem_post(&sem_empty);

       /* Teste de primalidade FORA da seção crítica (paralelismo) */
       int prime = is_prime(item);

       if (!quiet) {
           if (prime)
               printf("[C%d] %d eh PRIMO\n", id, item);
           else
               printf("[C%d] %d nao eh primo\n", id, item);
       }
   }
   return NULL;
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */
int main(int argc, char *argv[])
{
   if (argc < 4) {
       fprintf(stderr,
           "Uso: %s <N> <Np> <Nc> [-q] [-log]\n"
           "  N   : tamanho do buffer\n"
           "  Np  : threads produtoras\n"
           "  Nc  : threads consumidoras\n"
           "  -q  : modo silencioso\n"
           "  -log: salva log de ocupacao\n", argv[0]);
       return EXIT_FAILURE;
   }

   int N = atoi(argv[1]);
   Np    = atoi(argv[2]);
   Nc    = atoi(argv[3]);

   for (int i = 4; i < argc; i++) {
       if (strcmp(argv[i], "-q")   == 0) quiet  = 1;
       if (strcmp(argv[i], "-log") == 0) do_log = 1;
   }

   if (N <= 0 || Np <= 0 || Nc <= 0) {
       fprintf(stderr, "Erro: N, Np e Nc devem ser > 0\n");
       return EXIT_FAILURE;
   }

   /* ---------- Inicialização ---------- */

   /* Buffer */
   cb.data = malloc(N * sizeof(int));
   cb.size = N;
   cb.in = cb.out = 0;

   /* Semáforos */
   sem_init(&sem_empty, 0, N);   /* N posições livres  */
   sem_init(&sem_full,  0, 0);   /* 0 itens disponíveis */
   sem_init(&sem_mutex, 0, 1);   /* mutex binário       */

   /* Log de ocupação */
   if (do_log) {
       occ_max_size = 3 * M;
       occ_log = malloc(occ_max_size * sizeof(int));
   }

   /* ---------- Criação das threads ---------- */

   pthread_t *producers = malloc(Np * sizeof(pthread_t));
   pthread_t *consumers = malloc(Nc * sizeof(pthread_t));

   double t_start = now_sec();

   for (int i = 0; i < Np; i++)
       pthread_create(&producers[i], NULL, producer_func, (void *)(long)i);
   for (int i = 0; i < Nc; i++)
       pthread_create(&consumers[i], NULL, consumer_func, (void *)(long)i);

   /* ---------- Aguarda todas as threads ---------- */

   for (int i = 0; i < Np; i++)
       pthread_join(producers[i], NULL);
   for (int i = 0; i < Nc; i++)
       pthread_join(consumers[i], NULL);

   double t_end = now_sec();
   double elapsed = t_end - t_start;
   int final_consumed = atomic_load(&total_consumed);

   /* ---------- Métricas ---------- */

   fprintf(stderr, "\n============ METRICAS ============\n");
   fprintf(stderr, "Buffer (N)        : %d\n", N);
   fprintf(stderr, "Produtores (Np)   : %d\n", Np);
   fprintf(stderr, "Consumidores (Nc) : %d\n", Nc);
   fprintf(stderr, "Total consumido   : %d\n", final_consumed);
   fprintf(stderr, "Tempo total       : %.6f s\n", elapsed);
   fprintf(stderr, "Vazao             : %.2f nums/s\n",
           elapsed > 0 ? final_consumed / elapsed : 0.0);
   fprintf(stderr, "==================================\n");

   /* Linha CSV para coleta automática */
   fprintf(stderr, "CSV: %d,%d,%d,%.6f,%.2f\n",
           N, Np, Nc, elapsed,
           elapsed > 0 ? final_consumed / elapsed : 0.0);

   /* ---------- Salva log de ocupação ---------- */

   if (do_log && occ_log) {
       char filename[256];
       snprintf(filename, sizeof(filename),
                "occupancy_N%d_Np%d_Nc%d.csv", N, Np, Nc);
       FILE *f = fopen(filename, "w");
       if (f) {
           fprintf(f, "operation,occupancy\n");
           for (int i = 0; i < occ_idx; i++)
               fprintf(f, "%d,%d\n", i, occ_log[i]);
           fclose(f);
           fprintf(stderr, "Log de ocupacao salvo em: %s\n", filename);
       }
   }

   /* ---------- Limpeza ---------- */

   free(cb.data);
   free(producers);
   free(consumers);
   if (occ_log) free(occ_log);
   sem_destroy(&sem_empty);
   sem_destroy(&sem_full);
   sem_destroy(&sem_mutex);

   return EXIT_SUCCESS;
}