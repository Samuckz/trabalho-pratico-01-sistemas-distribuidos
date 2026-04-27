#!/usr/bin/env python3
"""
plot_semaphores.py — Gera gráficos de tempo médio e ocupação do buffer.

Uso:
 python3 plot_semaphores.py results_semaphores.csv [occupancy_logs/]
"""

import sys
import os
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker
import numpy as np

def plot_execution_times(df):
   """
   Gráfico: tempo médio de execução x combinação (Np,Nc),
   uma curva por valor de N.
   """
   df['combo'] = df.apply(lambda r: f"({int(r.Np)},{int(r.Nc)})", axis=1)
   combos_order = ['(1,1)', '(1,2)', '(1,4)', '(1,8)', '(2,1)', '(4,1)', '(8,1)']

   stats = df.groupby(['N', 'combo']).agg(
       time_mean=('time', 'mean'),
       time_std=('time', 'std')
   ).reset_index()

   fig, ax = plt.subplots(figsize=(12, 6))

   n_values = sorted(stats['N'].unique())
   colors = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728']
   markers = ['o', 's', '^', 'D']

   x = np.arange(len(combos_order))
   width = 0.7 / len(n_values)

   for i, n_val in enumerate(n_values):
       subset = stats[stats['N'] == n_val].set_index('combo')
       means = [subset.loc[c, 'time_mean'] if c in subset.index else 0
                for c in combos_order]
       stds  = [subset.loc[c, 'time_std'] if c in subset.index else 0
                for c in combos_order]

       offset = (i - len(n_values)/2 + 0.5) * width
       ax.bar(x + offset, means, width, yerr=stds, capsize=3,
              label=f'N = {n_val}', color=colors[i % len(colors)],
              edgecolor='black', alpha=0.85)

   ax.set_xticks(x)
   ax.set_xticklabels(combos_order)
   ax.set_xlabel('Combinação (Np, Nc)')
   ax.set_ylabel('Tempo médio de execução (s)')
   ax.set_title(f'Tempo Médio de Execução — Produtor/Consumidor com Semáforos (M={100000})')
   ax.legend(title='Tamanho do buffer (N)')
   ax.grid(axis='y', alpha=0.3)

   plt.tight_layout()
   plt.savefig('semaphores_time.png', dpi=150)
   print("[*] Gráfico salvo: semaphores_time.png")
   plt.show()

   # ----- Versão com curvas (linhas) -----
   fig, ax = plt.subplots(figsize=(12, 6))

   for i, n_val in enumerate(n_values):
       subset = stats[stats['N'] == n_val].set_index('combo')
       means = [subset.loc[c, 'time_mean'] if c in subset.index else 0
                for c in combos_order]
       stds  = [subset.loc[c, 'time_std'] if c in subset.index else 0
                for c in combos_order]

       ax.errorbar(x, means, yerr=stds, marker=markers[i % len(markers)],
                    label=f'N = {n_val}', color=colors[i % len(colors)],
                    linewidth=2, capsize=4)

   ax.set_xticks(x)
   ax.set_xticklabels(combos_order)
   ax.set_xlabel('Combinação (Np, Nc)')
   ax.set_ylabel('Tempo médio de execução (s)')
   ax.set_title(f'Tempo Médio de Execução — Curvas por N (M={100000})')
   ax.legend(title='Tamanho do buffer (N)')
   ax.grid(alpha=0.3)

   plt.tight_layout()
   plt.savefig('semaphores_time_lines.png', dpi=150)
   print("[*] Gráfico salvo: semaphores_time_lines.png")
   plt.show()

def plot_occupancy(occ_dir):
   """
   Gráficos de ocupação do buffer ao longo do tempo,
   um subplot por combinação (Np,Nc) para cada N.
   """
   combos = [(1,1), (1,2), (1,4), (1,8), (2,1), (4,1), (8,1)]
   n_values = [1, 10, 100, 1000]

   for n_val in n_values:
       fig, axes = plt.subplots(2, 4, figsize=(20, 8))
       axes = axes.flatten()
       fig.suptitle(f'Ocupação do Buffer — N = {n_val}', fontsize=14)

       for idx, (np, nc) in enumerate(combos):
           ax = axes[idx]
           fname = os.path.join(occ_dir, f'occupancy_N{n_val}_Np{np}_Nc{nc}.csv')

           if os.path.exists(fname):
               occ = pd.read_csv(fname)

               # Amostra para não sobrecarregar o gráfico
               if len(occ) > 5000:
                   step = len(occ) // 5000
                   occ_sampled = occ.iloc[::step]
               else:
                   occ_sampled = occ

               ax.plot(occ_sampled['operation'], occ_sampled['occupancy'],
                       linewidth=0.5, color='steelblue', alpha=0.7)
               ax.fill_between(occ_sampled['operation'], 0,
                               occ_sampled['occupancy'],
                               alpha=0.2, color='steelblue')
               ax.axhline(y=n_val, color='red', linestyle='--',
                          linewidth=0.8, label=f'N={n_val}')
               ax.set_ylim(0, n_val + 1)
           else:
               ax.text(0.5, 0.5, 'Arquivo\nnão encontrado',
                       ha='center', va='center', transform=ax.transAxes)

           ax.set_title(f'Np={np}, Nc={nc}', fontsize=10)
           ax.set_xlabel('Operação', fontsize=8)
           ax.set_ylabel('Ocupação', fontsize=8)

       # Esconde subplots extras
       for idx in range(len(combos), len(axes)):
           axes[idx].set_visible(False)

       plt.tight_layout()
       outname = f'occupancy_N{n_val}.png'
       plt.savefig(outname, dpi=150)
       print(f"[*] Gráfico salvo: {outname}")
       plt.show()

def main():
   if len(sys.argv) < 2:
       print(f"Uso: {sys.argv[0]} <results_semaphores.csv> [occupancy_logs/]")
       sys.exit(1)

   csv_path = sys.argv[1]
   df = pd.read_csv(csv_path)

   print("=" * 50)
   print("  Gerando gráficos de tempo de execução...")
   print("=" * 50)
   plot_execution_times(df)

   if len(sys.argv) >= 3:
       occ_dir = sys.argv[2]
       print("=" * 50)
       print("  Gerando gráficos de ocupação do buffer...")
       print("=" * 50)
       plot_occupancy(occ_dir)
   else:
       print("\n[!] Para gerar gráficos de ocupação, passe a pasta:")
       print(f"    python3 {sys.argv[0]} {csv_path} occupancy_logs/")

if __name__ == '__main__':
   main()