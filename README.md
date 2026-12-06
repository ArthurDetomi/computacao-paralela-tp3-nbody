# Trabalho Prático 3 - Simulação de N-Corpos (MPI + OpenMP)

Este repositório contém a implementação sequencial e paralela híbrida (MPI + OpenMP) do problema de N-Corpos, desenvolvido para a disciplina de Computação Paralela (2026/2) do Prof. Rafael Sachetto.

O objetivo do trabalho é calcular a evolução de um sistema de corpos sob influência gravitacional mútua, explorando o trade-off entre comunicação de memória distribuída (MPI) e compartilhada (OpenMP).

## 📋 Pré-requisitos

Para compilar e executar os programas, você precisará de:

- Compilador C (`gcc`)
- Utilitário `make`
- Implementação do MPI (`openmpi` ou `mpich`)
- Python 3 (para rodar os scripts de geração de inputs e gráficos)

No Ubuntu/Debian, instale com:

```bash
sudo apt install build-essential openmpi-bin libopenmpi-dev python3 python3-pip
pip install -r requirements.txt
```

---

## ⚠️ AVISO IMPORTANTE: Inclusão do MPI

O código-fonte deste projeto foi desenvolvido no meu ambiente Linux, onde o cabeçalho do MPI está localizado em um subdiretório. Por isso, nos arquivos `.c`, a diretiva está assim:

```c
#include <mpi/mpi.h>
```

**Se você for compilar em outro sistema operacional (como macOS ou outra distribuição Linux) e receber um erro de "arquivo não encontrado"**, altere a linha acima para:

```c
#include <mpi.h>
```

_(Basta remover o `mpi/` da frente)._

---

## 🛠️ Como Compilar e Executar

O projeto está dividido em duas pastas principais: `sequencial/` e `paralelo/`.

### 1. Versão Sequencial

```bash
cd sequencial
make clean
make

# Execute passando o arquivo de entrada como argumento
./n_corpos input/entrada_media.txt
```

O tempo de execução será impresso no terminal e o resultado será salvo em `output/saida.txt`.

### 2. Versão Paralela (MPI + OpenMP)

```bash
cd paralelo
make clean
make

# Execute definindo a quantidade de processos (-n) e de threads (OMP_NUM_THREADS)
export OMP_NUM_THREADS=4
mpirun --bind-to none -n 2 ./n_corpos_paralelo input/entrada_media.txt
```

_O comando acima roda com 2 processos MPI, cada um utilizando 4 threads OpenMP (totalizando 8 núcleos)._
_(A flag `--bind-to none` permite que o OpenMP distribua as threads livremente pelos núcleos do processador)._

---

## 📂 Estrutura do Repositório

- **`sequencial/`**: Código-fonte, Makefile e execução da versão de referência (sequencial).
- **`paralelo/`**: Código-fonte, Makefile e execução da versão híbrida (MPI + OpenMP).
- **`docs/TP3_COMP_PARALELA.pdf`**: Relatório técnico em PDF.
- **`graficos/`**: Gráficos gerados para o relatório (Tempo, Speedup e Eficiência).
- **`gerar_inputs.py`**: Script para gerar arquivos de entrada aleatórios com tamanhos massivos.
- **`gerar_graficos.py`**: Script de automação de benchmark (executa as versões em várias configurações e plota os gráficos).

---

## 📄 Formato dos Arquivos de Entrada

Os arquivos de entrada (localizados em `input/`) seguem o formato:

```text
N               # Número de corpos
N_STEPS         # Número de passos de tempo
dt              # Intervalo de tempo
massa px py vx vy   # Linha 1 (Corpo 1)
massa px py vx vy   # Linha 2 (Corpo 2)
...
```

Já estão inclusos no projeto 4 arquivos de teste pré-gerados: `entrada_media.txt`, `entrada_grande.txt`, `entrada_gigante.txt` e `entrada_extrema.txt`.

---

## 🐍 Scripts Python Auxiliares

- **`gerar_inputs.py`**: Gera os arquivos de entrada com as quantidades de corpos necessárias.
- **`gerar_graficos.py`**: Automatiza todo o benchmark. Ele compila as versões, roda as combinações de Processos x Threads, extrai os tempos e gera os gráficos na pasta `graficos/`.
- **`requirements.txt`**: Lista as dependências Python (Matplotlib e Numpy).

---

## 📊 Análise de Desempenho e Profiling

- **`gprof`**: Utilizado na versão sequencial para comprovar que a função `calcular_forcas` consome ~99% do tempo de CPU.
- **`Cachegrind`**: Utilizado para analisar a taxa de acertos na cache L1 e L3, comprovando que o algoritmo é _CPU-bound_ (a memória RAM não é o gargalo).
- **Instrumentação de Tempo**: Na versão paralela, a ferramenta `MPI_Wtime` foi utilizada internamente para medir o custo do `MPI_Allgatherv` a cada iteração.

Os dados completos, discussões e análises técnicas encontram-se no relatório PDF dentro da pasta `docs/`.
