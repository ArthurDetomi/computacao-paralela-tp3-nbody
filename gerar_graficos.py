#!/usr/bin/env python3
"""
Script de Benchmark para o problema N-Corpos (MPI + OpenMP)
Itera sobre todas as entradas e gera gráficos comparativos (2x2 subplots).
"""

import subprocess
import re
import os
import json
import matplotlib.pyplot as plt
import numpy as np

# --- CONFIGURAÇÕES ---
ENTRADAS = [
    'input/entrada_media.txt',
    'input/entrada_grande.txt',
    'input/entrada_gigante.txt',
    'input/entrada_extrema.txt'
]

REPETICOES = 3 # Rodar 3 vezes e pegar a mediana para evitar ruído

# Matriz de testes: (Processos MPI, Threads OpenMP)
CONFIGS = [
    (2, 1), (2, 2), (2, 4), (2, 8),
    (4, 1), (4, 2), (4, 4),
    (8, 1), (8, 2)
]

# Regex para capturar os tempos
REGEX_SEQ = r"Tempo Real:\s*([0-9]+\.[0-9]+)"
REGEX_PAR = r"Tempo total:\s*([0-9]+\.[0-9]+)"

def compilar_programas():
    print("Compilando versão sequencial...")
    subprocess.run(['make', 'clean'], cwd='sequencial', check=True, stdout=subprocess.DEVNULL)
    subprocess.run(['make'], cwd='sequencial', check=True, stdout=subprocess.DEVNULL)
    
    print("Compilando versão paralela (MPI + OpenMP)...")
    subprocess.run(['make', 'clean'], cwd='paralelo', check=True, stdout=subprocess.DEVNULL)
    subprocess.run(['make'], cwd='paralelo', check=True, stdout=subprocess.DEVNULL)

def extrair_tempo(stdout, regex):
    match = re.search(regex, stdout)
    if match:
        return float(match.group(1))
    return None

def rodar_benchmark():
    compilar_programas()
    todos_dados = {}

    for entrada in ENTRADAS:
        nome_entrada = os.path.basename(entrada)
        print(f"\n{'='*50}\nIniciando benchmarks para: {nome_entrada}\n{'='*50}")

        if not os.path.exists(f'sequencial/{entrada}'):
            print(f"Erro: Arquivo '{entrada}' não encontrado em 'sequencial/'. Pulando...")
            continue

        dados = {'sequencial': 0.0, 'paralelo': {}}

        # 1. Rodar Sequencial
        print(f"Rodando versão Sequencial ({REPETICOES}x)...")
        tempos_seq = []
        for _ in range(REPETICOES):
            res = subprocess.run(['./n_corpos', entrada], cwd='sequencial', capture_output=True, text=True)
            t = extrair_tempo(res.stdout, REGEX_SEQ)
            if t: tempos_seq.append(t)
        
        if not tempos_seq:
            print("Erro ao capturar o tempo sequencial. Pulando esta entrada.")
            continue
            
        dados['sequencial'] = np.median(tempos_seq)
        print(f"-> Tempo Sequencial Mediano: {dados['sequencial']:.4f} s")

        # 2. Rodar Paralelo
        print(f"{'Config':<15} {'Tempo (s)':<12} {'Speedup':<10} {'Eficiência':<10}")
        print("-" * 50)

        for p, t in CONFIGS:
            config_str = f"{p}P x {t}T"
            tempos_par = []
            
            env = os.environ.copy()
            env['OMP_NUM_THREADS'] = str(t)
            
            cmd = ['mpirun', '--bind-to', 'none', '-n', str(p), './n_corpos_paralelo', entrada]
            
            for _ in range(REPETICOES):
                res = subprocess.run(cmd, cwd='paralelo', env=env, capture_output=True, text=True)
                tempo = extrair_tempo(res.stdout, REGEX_PAR)
                if tempo:
                    tempos_par.append(tempo)
            
            if tempos_par:
                t_par = np.median(tempos_par)
                speedup = dados['sequencial'] / t_par
                nucleos_totais = p * t
                eficiencia = speedup / nucleos_totais
                
                dados['paralelo'][config_str] = {
                    'p': p, 't': t, 'cores': nucleos_totais,
                    'tempo': t_par, 'speedup': speedup, 'eficiencia': eficiencia
                }
                print(f"{config_str:<15} {t_par:<12.4f} {speedup:<10.2f}x {eficiencia*100:<9.1f}%")
            else:
                print(f"{config_str:<15} [ERRO NA EXECUÇÃO]")
        
        todos_dados[nome_entrada] = dados

    with open('resultados_nbody.json', 'w') as f:
        json.dump(todos_dados, f, indent=4)
    print("\n[+] Todos os dados salvos em 'resultados_nbody.json'")
    
    return todos_dados

def gerar_graficos(dados_completos):
    if not dados_completos:
        print("Sem dados para gerar gráficos.")
        return

    entradas = list(dados_completos.keys())
    procs_unicos = [2, 4, 8]

    def configurar_grid():
        fig, axs = plt.subplots(2, 2, figsize=(15, 10))
        axs = axs.flatten()
        return fig, axs

    # ---------------------------------------------------------
    # 1. Gráfico de TEMPO
    # ---------------------------------------------------------
    fig, axs = configurar_grid()
    for i, entrada in enumerate(entradas):
        if i >= 4: break
        dados = dados_completos[entrada]
        configs = list(dados['paralelo'].keys())
        tempos = [dados['paralelo'][c]['tempo'] for c in configs]
        
        x = np.arange(len(configs))
        axs[i].bar(x, tempos, color='#2c7bb6', alpha=0.8)
        axs[i].axhline(y=dados['sequencial'], color='red', linestyle='--', label='Sequencial')
        axs[i].set_xticks(x)
        axs[i].set_xticklabels(configs, rotation=45, fontsize=9)
        axs[i].set_ylabel('Tempo (s)')
        axs[i].set_title(f'{entrada}')
        axs[i].grid(axis='y', alpha=0.3)
        axs[i].legend()
    
    plt.suptitle('Tempo de Execução: MPI + OpenMP (por tamanho de entrada)', fontsize=16)
    plt.tight_layout()
    plt.savefig('graficos/nbody_tempo.png', dpi=150)
    plt.close()

    # ---------------------------------------------------------
    # 2. Gráfico de SPEEDUP
    # ---------------------------------------------------------
    fig, axs = configurar_grid()
    for i, entrada in enumerate(entradas):
        if i >= 4: break
        dados = dados_completos[entrada]
        
        cores_max = max([d['cores'] for d in dados['paralelo'].values()]) if dados['paralelo'] else 16
        axs[i].plot([0, cores_max], [0, cores_max], 'k--', label='Ideal (Linear)')

        for p in procs_unicos:
            d_proc = [d for c, d in dados['paralelo'].items() if d['p'] == p]
            d_proc.sort(key=lambda x: x['cores'])
            if not d_proc: continue
            x_cores = [d['cores'] for d in d_proc]
            y_speed = [d['speedup'] for d in d_proc]
            axs[i].plot(x_cores, y_speed, marker='o', label=f'{p} Processos MPI')
            
        axs[i].set_xlabel('Total de Núcleos Utilizados')
        axs[i].set_ylabel('Speedup')
        axs[i].set_title(f'{entrada}')
        axs[i].grid(True, alpha=0.3)
        axs[i].legend(fontsize='small')

    plt.suptitle('Speedup vs Núcleos (por tamanho de entrada)', fontsize=16)
    plt.tight_layout()
    plt.savefig('graficos/nbody_speedup.png', dpi=150)
    plt.close()

    # ---------------------------------------------------------
    # 3. Gráfico de EFICIÊNCIA
    # ---------------------------------------------------------
    fig, axs = configurar_grid()
    for i, entrada in enumerate(entradas):
        if i >= 4: break
        dados = dados_completos[entrada]
        
        cores_unicos = sorted(list(set(d['cores'] for d in dados['paralelo'].values())))
        if not cores_unicos: continue

        bar_width = 0.2
        x_base = np.arange(len(cores_unicos))
        
        for j, p in enumerate(procs_unicos):
            d_proc = [d for c, d in dados['paralelo'].items() if d['p'] == p]
            eficiencias_p = []
            for c in cores_unicos:
                match = next((d['eficiencia'] for d in d_proc if d['cores'] == c), 0)
                eficiencias_p.append(match)
                
            offset = (j - len(procs_unicos)/2 + 0.5) * bar_width
            axs[i].bar(x_base + offset, eficiencias_p, width=bar_width, label=f'{p} Processos MPI')

        axs[i].axhline(y=1.0, color='red', linestyle='--', label='Ideal (100%)')
        axs[i].set_xticks(x_base)
        axs[i].set_xticklabels(cores_unicos)
        axs[i].set_xlabel('Total de Núcleos')
        axs[i].set_ylabel('Eficiência')
        axs[i].set_title(f'{entrada}')
        axs[i].grid(axis='y', alpha=0.3)
        axs[i].legend(fontsize='small')

    plt.suptitle('Eficiência do Algoritmo Híbrido (por tamanho de entrada)', fontsize=16)
    plt.tight_layout()
    plt.savefig('graficos/nbody_eficiencia.png', dpi=150)
    plt.close()

    print("[+] Gráficos salvos na pasta 'graficos/'")

if __name__ == '__main__':
    os.makedirs('graficos', exist_ok=True)
    resultados = rodar_benchmark()
    if resultados:
        gerar_graficos(resultados)