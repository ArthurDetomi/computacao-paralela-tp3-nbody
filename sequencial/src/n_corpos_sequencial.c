#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/tempo.h"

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

Corpo *simular_N_corpos(Corpo *corpos) {
  Corpo *novos_corpos = (Corpo *)malloc(N * sizeof(Corpo));

  for (int i = 0; i < N_STEPS; i++) {
    for (int j = 0; j < N; j++) {
      Corpo corpo_atual = corpos[j];
      double fx, fy;
      calcular_forcas(j, corpos, &fx, &fy);

      double ax = fx / corpo_atual.massa;
      double ay = fy / corpo_atual.massa;
      double vx = corpo_atual.vel_x + ax * dt;
      double vy = corpo_atual.vel_y + ay * dt;

      novos_corpos[j].pos_x = corpo_atual.pos_x + vx * dt;
      novos_corpos[j].pos_y = corpo_atual.pos_y + vy * dt;
      novos_corpos[j].massa = corpo_atual.massa;
      novos_corpos[j].vel_x = vx;
      novos_corpos[j].vel_y = vy;
    }

    // TRUQUE DE MESTRE: Troca de ponteiros em vez de cópia (O(1))
    Corpo *temp = corpos;
    corpos = novos_corpos;
    novos_corpos = temp;
  }

  free(novos_corpos);

  return corpos;
}

int main(int argc, char *argv[]) {
  // Inicio: Leitura da entrada
  if (argc < 2) {
    printf("Falta especificar o path do arquivo de entrada!\n");
    exit(1);
  }

  char *entrada_path = argv[1];

  FILE *arq_entrada = fopen(entrada_path, "r");

  if (arq_entrada == NULL) {
    printf("Arquivo de entrada inválido!\n");
    exit(1);
  }

  fscanf(arq_entrada, "%d", &N);
  fscanf(arq_entrada, "%d", &N_STEPS);
  fscanf(arq_entrada, "%lf", &dt);

  Corpo *corpos = malloc(sizeof(Corpo) * N);

  if (corpos == NULL) {
    printf("Erro ao alocar memória!\n");
    exit(1);
  }

  for (int i = 0; i < N; i++) {
    fscanf(arq_entrada, "%lf %lf %lf %lf %lf", &corpos[i].massa,
           &corpos[i].pos_x, &corpos[i].pos_y, &corpos[i].vel_x,
           &corpos[i].vel_y);
  }

  fclose(arq_entrada);
  arq_entrada = NULL;
  // Fim: leitura da entrada

  // Inicio: simulação N corpos
  Temporizador tempo_total;
  iniciarTemporizador(&tempo_total);

  corpos = simular_N_corpos(corpos);

  finalizarTemporizador(&tempo_total);
  printf("Tempo total de execução:\n");
  imprimirTempos(&tempo_total);
  // Fim: simulação N corpos

  // Inicio: gravação da saída
  FILE *arq_saida = fopen(OUTPUT_PATH, "w");

  if (arq_saida == NULL) {
    printf("Falha ao gravar arquivo de saída!");
    exit(1);
  }

  fprintf(arq_saida, "%d\n", N);
  fprintf(arq_saida, "%d\n", N_STEPS);
  fprintf(arq_saida, "%lf\n", dt);
  for (int i = 0; i < N; i++) {
    fprintf(arq_saida, "%lf %lf %lf %lf %lf\n", corpos[i].massa,
            corpos[i].pos_x, corpos[i].pos_y, corpos[i].vel_x, corpos[i].vel_y);
  }

  free(corpos);
  fclose(arq_saida);
  arq_saida = NULL;
  // Fim: gravação da saída
  return 0;
}