========================================================================
TRABALHO PRÁTICO 3 - SIMULAÇÃO DE N-CORPOS (MPI + OPENMP)
Aluno: Geraldo Arthur Detomi
Disciplina: Computação Paralela - Prof. Rafael Sachetto
========================================================================

1. ONDE ESTÁ O RELATÓRIO?
------------------------------------------------------------------------
O relatório técnico completo em PDF está no caminho:
-> docs/TP3_COMP_PARALELA.pdf

Os gráficos gerados (Tempo, Speedup e Eficiência) estão na pasta:
-> graficos/

2. PRÉ-REQUISITOS
------------------------------------------------------------------------
Para compilar e rodar, é necessário ter instalado:
- GCC e Make
- OpenMP (já incluso no GCC)
- MPI (OpenMPI ou MPICH)
- Python 3 (opcional, usado apenas para gerar gráficos)

No Ubuntu/Debian, instale com:
$ sudo apt install build-essential openmpi-bin libopenmpi-dev


3. ⚠️ AVISO IMPORTANTE SOBRE O INCLUDE DO MPI
------------------------------------------------------------------------
O código foi desenvolvido no meu ambiente Linux, onde a biblioteca MPI
está em um subdiretório. Por isso, nos arquivos .c está escrito:
#include <mpi/mpi.h>

Se o senhor for compilar e receber um erro de "arquivo não encontrado",
basta abrir o arquivo .c e alterar para:
#include <mpi.h>
(Remover o "mpi/" da frente).


4. COMO COMPILAR E EXECUTAR A VERSÃO SEQUENCIAL
------------------------------------------------------------------------
$ cd sequencial
$ make clean
$ make
$ ./n_corpos input/entrada_media.txt

- O tempo de execução aparecerá no terminal.
- O resultado final será salvo em: sequencial/output/saida.txt


5. COMO COMPILAR E EXECUTAR A VERSÃO PARALELA
------------------------------------------------------------------------
$ cd paralelo
$ make clean
$ make

Exemplo de execução (2 processos MPI x 4 threads OpenMP = 8 núcleos):
$ export OMP_NUM_THREADS=4
$ mpirun --bind-to none -n 2 ./n_corpos_paralelo input/entrada_media.txt

*A flag "--bind-to none" é recomendada para permitir que o OpenMP 
distribua as threads livremente pelos núcleos físicos da máquina.*
- O tempo total aparecerá no terminal.
- O resultado final será salvo em: paralelo/output/saida.txt


6. ARQUIVOS DE ENTRADA DISPONÍVEIS
------------------------------------------------------------------------
Na pasta "input/" de ambas as versões, já existem 4 arquivos prontos:
- entrada_media.txt    (N=2.000)
- entrada_grande.txt   (N=10.000)
- entrada_gigante.txt  (N=30.000)
- entrada_extrema.txt  (N=50.000)

Para testar outro tamanho, basta trocar o nome do arquivo no argumento.


7. SOBRE OS SCRIPTS PYTHON
------------------------------------------------------------------------
Os arquivos .py na raiz do projeto (gerar_inputs.py e gerar_graficos.py) 
são apenas ferramentas de automação que usei para gerar as entradas
e rodar o benchmark de tempos. O foco da avaliação é o código em C.
========================================================================