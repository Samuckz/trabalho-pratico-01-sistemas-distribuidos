/*
* Sistemas Distribuídos - CEFET-MG
* TP1 - Parte 2: Produtor-Consumidor com Anonymous Pipes
*
* Compilar: gcc -o pipes pipes.c -lm
* Executar: ./pipes <quantidade> [-q]
*   -q: modo silencioso (sem impressão por número, apenas métricas)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <math.h>
#include <errno.h>

#define MSG_SIZE 20  /* Tamanho fixo da mensagem no pipe (bytes) */

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */

/* Leitura exata de 'count' bytes do fd (trata leituras parciais) */
static ssize_t read_exact(int fd, void *buf, size_t count)
{
   size_t total = 0;
   while (total < count) {
       ssize_t r = read(fd, (char *)buf + total, count - total);
       if (r < 0) {
           if (errno == EINTR) continue; /* sinal interrompeu, tenta de novo */
           return -1;
       }
       if (r == 0) return 0; /* EOF */
       total += r;
   }
   return (ssize_t)total;
}

/* Escrita exata de 'count' bytes no fd (trata escritas parciais) */
static ssize_t write_exact(int fd, const void *buf, size_t count)
{
   size_t total = 0;
   while (total < count) {
       ssize_t w = write(fd, (const char *)buf + total, count - total);
       if (w < 0) {
           if (errno == EINTR) continue;
           return -1;
       }
       total += w;
   }
   return (ssize_t)total;
}

/* Retorna tempo monotônico em segundos (alta resolução) */
static double now_sec(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return ts.tv_sec + ts.tv_nsec / 1.0e9;
}

/* ------------------------------------------------------------------ */
/* Teste de primalidade (trial division otimizado)                     */
/* ------------------------------------------------------------------ */
static int is_prime(long n)
{
   if (n < 2)           return 0;
   if (n == 2 || n == 3) return 1;
   if (n % 2 == 0 || n % 3 == 0) return 0;
   for (long i = 5; i * i <= n; i += 6) {
       if (n % i == 0 || n % (i + 2) == 0)
           return 0;
   }
   return 1;
}

/* ------------------------------------------------------------------ */
/* Produtor (processo pai)                                             */
/* ------------------------------------------------------------------ */
static void producer(int write_fd, int count)
{
   char buf[MSG_SIZE + 1];
   long num = 1; /* N_0 = 1 */

   srand((unsigned)time(NULL) ^ getpid());

   /* Envia N_0 */
   snprintf(buf, sizeof(buf), "%0*ld", MSG_SIZE, num);
   write_exact(write_fd, buf, MSG_SIZE);

   /* Gera N_1 .. N_{count-1} */
   for (int i = 1; i < count; i++) {
       int delta = (rand() % 100) + 1;   /* Δ ∈ [1, 100] */
       num += delta;
       snprintf(buf, sizeof(buf), "%0*ld", MSG_SIZE, num);
       write_exact(write_fd, buf, MSG_SIZE);
   }

   /* Sinaliza término com 0 */
   snprintf(buf, sizeof(buf), "%0*d", MSG_SIZE, 0);
   write_exact(write_fd, buf, MSG_SIZE);
}

/* ------------------------------------------------------------------ */
/* Consumidor (processo filho)                                         */
/* ------------------------------------------------------------------ */
static void consumer(int read_fd, int quiet)
{
   char buf[MSG_SIZE + 1];
   buf[MSG_SIZE] = '\0';

   int total   = 0;
   int primes  = 0;
   long largest_prime = 0;
   long largest_num   = 0;

   double t_start = now_sec();

   while (1) {
       ssize_t r = read_exact(read_fd, buf, MSG_SIZE);
       if (r <= 0) break;

       long num = atol(buf);
       if (num == 0) break;   /* sinal de término */

       total++;
       if (num > largest_num) largest_num = num;

       if (is_prime(num)) {
           primes++;
           if (num > largest_prime) largest_prime = num;
           if (!quiet)
               printf("[Consumidor] %ld eh PRIMO\n", num);
       } else {
           if (!quiet)
               printf("[Consumidor] %ld nao eh primo\n", num);
       }
   }

   double t_end = now_sec();
   double elapsed = t_end - t_start;

   /* Métricas do consumidor (para stderr, não polui stdout) */
   fprintf(stderr, "\n========== METRICAS DO CONSUMIDOR ==========\n");
   fprintf(stderr, "Numeros consumidos   : %d\n", total);
   fprintf(stderr, "Primos encontrados   : %d\n", primes);
   fprintf(stderr, "Percentual de primos : %.2f%%\n",
           total > 0 ? 100.0 * primes / total : 0.0);
   fprintf(stderr, "Maior numero recebido: %ld\n", largest_num);
   fprintf(stderr, "Maior primo recebido : %ld\n", largest_prime);
   fprintf(stderr, "Tempo de consumo     : %.6f s\n", elapsed);
   fprintf(stderr, "Vazao (consumo)      : %.2f nums/s\n",
           elapsed > 0 ? total / elapsed : 0.0);
   fprintf(stderr, "=============================================\n");

   /* Linha CSV para facilitar coleta automática:
    * total, primes, elapsed, throughput */
   fprintf(stderr, "CSV_CONSUMER: %d,%d,%.6f,%.2f\n",
           total, primes, elapsed,
           elapsed > 0 ? total / elapsed : 0.0);
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */
int main(int argc, char *argv[])
{
   if (argc < 2 || argc > 3) {
       fprintf(stderr, "Uso: %s <quantidade> [-q]\n", argv[0]);
       fprintf(stderr, "  -q : modo silencioso (apenas metricas)\n");
       return EXIT_FAILURE;
   }

   int count = atoi(argv[1]);
   if (count <= 0) {
       fprintf(stderr, "Erro: quantidade deve ser > 0\n");
       return EXIT_FAILURE;
   }

   int quiet = 0;
   if (argc == 3 && strcmp(argv[2], "-q") == 0)
       quiet = 1;

   /* Cria o pipe */
   int pipefd[2]; /* pipefd[0] = read end, pipefd[1] = write end */
   if (pipe(pipefd) == -1) {
       perror("pipe");
       return EXIT_FAILURE;
   }

   double t_global_start = now_sec();

   /* Fork */
   pid_t pid = fork();
   if (pid < 0) {
       perror("fork");
       return EXIT_FAILURE;
   }

   if (pid > 0) {
       /* ---- PROCESSO PAI: PRODUTOR ---- */
       close(pipefd[0]); /* fecha ponta de leitura */

       double t_prod_start = now_sec();
       producer(pipefd[1], count);
       double t_prod_end = now_sec();

       close(pipefd[1]); /* fecha ponta de escrita (EOF para consumidor) */

       /* Espera o filho terminar */
       int status;
       waitpid(pid, &status, 0);

       double t_global_end = now_sec();

       double prod_elapsed   = t_prod_end - t_prod_start;
       double global_elapsed = t_global_end - t_global_start;

       fprintf(stderr, "\n========== METRICAS DO PRODUTOR ============\n");
       fprintf(stderr, "Numeros produzidos   : %d\n", count);
       fprintf(stderr, "Tempo de producao    : %.6f s\n", prod_elapsed);
       fprintf(stderr, "Vazao (producao)     : %.2f nums/s\n",
               count / prod_elapsed);
       fprintf(stderr, "=============================================\n");

       fprintf(stderr, "\n========== METRICAS GLOBAIS ================\n");
       fprintf(stderr, "Tempo total (fim-a-fim): %.6f s\n", global_elapsed);
       fprintf(stderr, "=============================================\n");

       /* CSV global: count, prod_time, global_time */
       fprintf(stderr, "CSV_GLOBAL: %d,%.6f,%.6f\n",
               count, prod_elapsed, global_elapsed);

   } else {
       /* ---- PROCESSO FILHO: CONSUMIDOR ---- */
       close(pipefd[1]); /* fecha ponta de escrita */

       consumer(pipefd[0], quiet);

       close(pipefd[0]);
       _exit(EXIT_SUCCESS);
   }

   return EXIT_SUCCESS;
}