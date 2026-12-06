#include <mpi/mpi.h>

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include <omp.h>

#define OUTPUT_PATH "output/saida.txt"

int N;
int N_STEPS;
double dt;

typedef struct {
  double pos_x, pos_y;
  double massa, vel_x, vel_y;
} Corpo;

#define CONSTANTE_GRAVITACIONAL 6.67430e-11

#define SOFTENING 1e-3

double get_forca(double massa_i, double massa_j, double d, double r_cubo) {
  return CONSTANTE_GRAVITACIONAL * ((massa_i * massa_j * d) / r_cubo);
}

void calcular_forcas(int pos, Corpo *corpos, double *fx, double *fy) {
  Corpo corpo_atual = corpos[pos];

  *fx = *fy = 0.0;

  for (int i = 0; i < N; i++) {
    if (i == pos) {
      continue;
    }

    Corpo curr_corpo = corpos[i];

    double dx = curr_corpo.pos_x - corpo_atual.pos_x;
    double dy = curr_corpo.pos_y - corpo_atual.pos_y;

    double r_quadrado = (dx * dx) + (dy * dy) + (SOFTENING * SOFTENING);

    double r_cubo = r_quadrado * sqrt(r_quadrado);

    *fx += get_forca(corpo_atual.massa, curr_corpo.massa, dx, r_cubo);
    *fy += get_forca(corpo_atual.massa, curr_corpo.massa, dy, r_cubo);
  }
}

void criar_tipo_corpo(MPI_Datatype *tipo_corpo) {
  int blocos[5] = {1, 1, 1, 1, 1};

  MPI_Aint deslocamentos[5] = {offsetof(Corpo, pos_x), offsetof(Corpo, pos_y),
                               offsetof(Corpo, massa), offsetof(Corpo, vel_x),
                               offsetof(Corpo, vel_y)};

  MPI_Datatype tipos[5] = {MPI_DOUBLE, MPI_DOUBLE, MPI_DOUBLE, MPI_DOUBLE,
                           MPI_DOUBLE};

  MPI_Type_create_struct(5, blocos, deslocamentos, tipos, tipo_corpo);

  MPI_Type_commit(tipo_corpo);
}

void simular_N_corpos(Corpo *corpos_local, int tamanho_local, int inicio,
                      int *lens, int *disps, MPI_Datatype tipo_corpo) {
  Corpo *corpos_global = malloc(N * sizeof(Corpo));
  Corpo *novos_corpos = malloc(tamanho_local * sizeof(Corpo));

  if (corpos_global == NULL || novos_corpos == NULL) {
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  for (int i = 0; i < N_STEPS; i++) {
    // Todos os processos recebem o estado global atualizado.
    MPI_Allgatherv(corpos_local, tamanho_local, tipo_corpo, corpos_global, lens,
                   disps, tipo_corpo, MPI_COMM_WORLD);

// Cada processo atualiza somente seus próprios corpos.
#pragma omp parallel for schedule(static)
    for (int j = 0; j < tamanho_local; j++) {
      int indice_global = inicio + j;

      Corpo corpo_atual = corpos_global[indice_global];

      double fx, fy;
      calcular_forcas(indice_global, corpos_global, &fx, &fy);

      double ax = fx / corpo_atual.massa;
      double ay = fy / corpo_atual.massa;

      double vx = corpo_atual.vel_x + ax * dt;
      double vy = corpo_atual.vel_y + ay * dt;

      double px = corpo_atual.pos_x + vx * dt;
      double py = corpo_atual.pos_y + vy * dt;

      novos_corpos[j].pos_x = px;
      novos_corpos[j].pos_y = py;
      novos_corpos[j].massa = corpo_atual.massa;
      novos_corpos[j].vel_x = vx;
      novos_corpos[j].vel_y = vy;
    }

    // Atualiza o estado local para o próximo passo.
    for (int j = 0; j < tamanho_local; j++) {
      corpos_local[j] = novos_corpos[j];
    }
  }

  free(corpos_global);
  free(novos_corpos);
}

int main(int argc, char *argv[]) {
  int provided;

  MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);

  if (provided < MPI_THREAD_FUNNELED) {
    MPI_Abort(MPI_COMM_WORLD, 1);
  }
  int size, rank;

  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // Inicio: Leitura da entrada
  Corpo *corpos;

  MPI_Datatype tipo_corpo;

  criar_tipo_corpo(&tipo_corpo);

  if (rank == 0) {
    if (argc < 2) {
      printf("Falta especificar o path do arquivo de entrada!\n");
      MPI_Abort(MPI_COMM_WORLD, 1);
    }

    char *entrada_path = argv[1];

    FILE *arq_entrada = fopen(entrada_path, "r");

    if (arq_entrada == NULL) {
      fprintf(stderr, "Arquivo de entrada inválido!\n");
      MPI_Abort(MPI_COMM_WORLD, 1);
    }

    fscanf(arq_entrada, "%d", &N);
    fscanf(arq_entrada, "%d", &N_STEPS);
    fscanf(arq_entrada, "%lf", &dt);

    corpos = malloc(N * sizeof(Corpo));

    if (corpos == NULL) {
      MPI_Abort(MPI_COMM_WORLD, 1);
    }

    for (int i = 0; i < N; i++) {
      fscanf(arq_entrada, "%lf %lf %lf %lf %lf", &corpos[i].massa,
             &corpos[i].pos_x, &corpos[i].pos_y, &corpos[i].vel_x,
             &corpos[i].vel_y);
    }

    fclose(arq_entrada);
  }

  MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);
  MPI_Bcast(&N_STEPS, 1, MPI_INT, 0, MPI_COMM_WORLD);
  MPI_Bcast(&dt, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
  // Fim: leitura da entrada

  // distribuição
  int lens[size], disps[size];

  int quantidade = N;

  for (int i = 0; i < size; i++) {
    lens[i] = quantidade / size;
    disps[i] = 0;
  }

  int resto = quantidade % size;

  for (int i = 0; i < resto; i++) {
    lens[i]++;
  }

  disps[0] = 0;

  for (int i = 1; i < size; i++) {
    disps[i] = disps[i - 1] + lens[i - 1];
  }

  int tamanho_local = lens[rank];

  int inicio = disps[rank];
  int fim = inicio + tamanho_local - 1;
  Corpo *corpos_local = malloc(tamanho_local * sizeof(Corpo));

  if (corpos_local == NULL) {
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  MPI_Scatterv(corpos, lens, disps, tipo_corpo, corpos_local, tamanho_local,
               tipo_corpo, 0, MPI_COMM_WORLD);

  printf("Rank %d: Responsavel pelo intervalo [%d, %d]\n", rank, inicio, fim);

  // Inicio: simulação N corpos
  MPI_Barrier(MPI_COMM_WORLD);

  double inicio_tempo = MPI_Wtime();

  simular_N_corpos(corpos_local, tamanho_local, inicio, lens, disps,
                   tipo_corpo);

  double fim_tempo = MPI_Wtime();

  double tempo_local = fim_tempo - inicio_tempo;
  double tempo_total;

  MPI_Reduce(&tempo_local, &tempo_total, 1, MPI_DOUBLE, MPI_MAX, 0,
             MPI_COMM_WORLD);

  if (rank == 0) {
    printf("Tempo total: %.6f segundos\n", tempo_total);
  }

  MPI_Gatherv(corpos_local, tamanho_local, tipo_corpo, corpos, lens, disps,
              tipo_corpo, 0, MPI_COMM_WORLD);

  // Fim: simulação N corpos

  // Inicio: gravação da saída
  if (rank == 0) {
    FILE *arq_saida = fopen(OUTPUT_PATH, "w");

    if (arq_saida == NULL) {
      printf("Falha ao gravar arquivo de saída!");
      MPI_Finalize();
      exit(1);
    }

    fprintf(arq_saida, "%d\n", N);
    fprintf(arq_saida, "%d\n", N_STEPS);
    fprintf(arq_saida, "%lf\n", dt);
    for (int i = 0; i < N; i++) {
      fprintf(arq_saida, "%lf %lf %lf %lf %lf\n", corpos[i].massa,
              corpos[i].pos_x, corpos[i].pos_y, corpos[i].vel_x,
              corpos[i].vel_y);
    }

    fclose(arq_saida);
    arq_saida = NULL;
  }
  // Fim: gravação da saída

  free(corpos_local);

  if (rank == 0) {
    free(corpos);
  }

  MPI_Type_free(&tipo_corpo);

  MPI_Finalize();
  return 0;
}