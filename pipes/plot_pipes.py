#!/usr/bin/env python3
"""
plot_pipes.py — Gera gráficos de análise a partir do CSV do benchmark.

Uso: python3 plot_pipes.py results_pipes.csv
"""

import sys
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

def main():
   if len(sys.argv) < 2:
       print(f"Uso: {sys.argv[0]} <results_pipes.csv>")
       sys.exit(1)

   df = pd.read_csv(sys.argv[1])

   counts = sorted(df['count'].unique())

   # ---------- Gráfico 1: Tempo global médio por quantidade ----------
   fig, axes = plt.subplots(1, 3, figsize=(18, 5))

   stats = df.groupby('count').agg(
       global_mean=('global_time', 'mean'),
       global_std=('global_time', 'std'),
       throughput_mean=('throughput', 'mean'),
       throughput_std=('throughput', 'std'),
       primes_mean=('primes', 'mean'),
   ).reset_index()

   # 1a) Tempo médio de execução
   ax = axes[0]
   ax.bar(range(len(counts)), stats['global_mean'],
          yerr=stats['global_std'], capsize=5,
          color='steelblue', edgecolor='black', alpha=0.8)
   ax.set_xticks(range(len(counts)))
   ax.set_xticklabels(counts)
   ax.set_xlabel('Quantidade de números produzidos')
   ax.set_ylabel('Tempo médio (s)')
   ax.set_title('Tempo Global Médio de Execução')
   ax.grid(axis='y', alpha=0.3)

   # 1b) Vazão (throughput)
   ax = axes[1]
   ax.bar(range(len(counts)), stats['throughput_mean'],
          yerr=stats['throughput_std'], capsize=5,
          color='coral', edgecolor='black', alpha=0.8)
   ax.set_xticks(range(len(counts)))
   ax.set_xticklabels(counts)
   ax.set_xlabel('Quantidade de números produzidos')
   ax.set_ylabel('Vazão média (nums/s)')
   ax.set_title('Vazão do Consumidor')
   ax.grid(axis='y', alpha=0.3)

   # 1c) Primos encontrados (média)
   ax = axes[2]
   ax.bar(range(len(counts)), stats['primes_mean'],
          color='seagreen', edgecolor='black', alpha=0.8)
   ax.set_xticks(range(len(counts)))
   ax.set_xticklabels(counts)
   ax.set_xlabel('Quantidade de números produzidos')
   ax.set_ylabel('Primos encontrados (média)')
   ax.set_title('Quantidade de Primos Encontrados')
   ax.grid(axis='y', alpha=0.3)

   plt.tight_layout()
   plt.savefig('pipes_metrics.png', dpi=150)
   plt.show()
   print("[*] Gráfico salvo em: pipes_metrics.png")

   # ---------- Gráfico 2: Distribuição dos tempos (boxplot) ----------
   fig, ax = plt.subplots(figsize=(8, 5))
   data_by_count = [df[df['count'] == c]['global_time'].values for c in counts]
   bp = ax.boxplot(data_by_count, labels=counts, patch_artist=True)
   for patch in bp['boxes']:
       patch.set_facecolor('lightskyblue')
   ax.set_xlabel('Quantidade de números produzidos')
   ax.set_ylabel('Tempo global (s)')
   ax.set_title('Distribuição do Tempo de Execução (10 runs)')
   ax.grid(axis='y', alpha=0.3)

   plt.tight_layout()
   plt.savefig('pipes_boxplot.png', dpi=150)
   plt.show()
   print("[*] Gráfico salvo em: pipes_boxplot.png")

   # ---------- Gráfico 3: Tempo produtor vs tempo consumidor ----------
   fig, ax = plt.subplots(figsize=(8, 5))
   prod_means = df.groupby('count')['prod_time'].mean()
   cons_means = df.groupby('count')['consumer_time'].mean()

   x = np.arange(len(counts))
   width = 0.35
   ax.bar(x - width/2, prod_means.values, width, label='Produtor',
          color='steelblue', edgecolor='black', alpha=0.8)
   ax.bar(x + width/2, cons_means.values, width, label='Consumidor',
          color='coral', edgecolor='black', alpha=0.8)
   ax.set_xticks(x)
   ax.set_xticklabels(counts)
   ax.set_xlabel('Quantidade de números')
   ax.set_ylabel('Tempo médio (s)')
   ax.set_title('Tempo Médio: Produtor vs Consumidor')
   ax.legend()
   ax.grid(axis='y', alpha=0.3)

   plt.tight_layout()
   plt.savefig('pipes_prod_vs_cons.png', dpi=150)
   plt.show()
   print("[*] Gráfico salvo em: pipes_prod_vs_cons.png")

if __name__ == '__main__':
   main()