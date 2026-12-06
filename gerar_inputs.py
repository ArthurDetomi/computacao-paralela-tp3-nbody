import os
import random

def gerar_entrada(filename, n_corpos, n_steps, dt=0.01):
    os.makedirs('input', exist_ok=True)
    caminho = os.path.join('input', filename)
    
    print(f"Gerando {filename} (N={n_corpos}, Steps={n_steps})...")
    
    with open(caminho, 'w') as f:
        # Cabeçalho
        f.write(f"{n_corpos}\n")
        f.write(f"{n_steps}\n")
        f.write(f"{dt}\n")
        
        # Corpos
        for _ in range(n_corpos):
            # Massa entre 1.0 e 100.0
            massa = random.uniform(1.0, 100.0)
            # Posição entre -1000 e 1000 (evita overflow muito rápido)
            pos_x = random.uniform(-1000.0, 1000.0)
            pos_y = random.uniform(-1000.0, 1000.0)
            # Velocidade entre -10 e 10
            vel_x = random.uniform(-10.0, 10.0)
            vel_y = random.uniform(-10.0, 10.0)
            
            f.write(f"{massa:.6f} {pos_x:.6f} {pos_y:.6f} {vel_x:.6f} {vel_y:.6f}\n")
            
    tamanho_mb = os.path.getsize(caminho) / (1024 * 1024)
    print(f" -> Concluído: {caminho} ({tamanho_mb:.2f} MB)")

if __name__ == '__main__':
    # NÍVEL 1: Médio (Roda rápido, bom para testar a lógica)
    # 2.000 ^ 2 = 4 milhões de iterações por passo
    gerar_entrada('entrada_media.txt', n_corpos=2000, n_steps=100)

    # NÍVEL 2: Grande (Já começa a demorar na versão sequencial)
    # 5.000 ^ 2 = 25 milhões de iterações por passo
    gerar_entrada('entrada_grande.txt', n_corpos=5000, n_steps=100)

    # NÍVEL 3: Gigante (Excelente para ver o speedup real do paralelo)
    # 10.000 ^ 2 = 100 milhões de iterações por passo
    gerar_entrada('entrada_gigante.txt', n_corpos=10000, n_steps=50)

    # NÍVEL 4: Extremo (Vai levar minutos ou até horas no sequencial)
    # 20.000 ^ 2 = 400 milhões de iterações por passo
    # (Pode travar seu PC se não tiver RAM suficiente, mas 20k corpos é ~1.6MB, tranquilo)
    gerar_entrada('entrada_extrema.txt', n_corpos=20000, n_steps=20)