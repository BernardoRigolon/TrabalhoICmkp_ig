# Mochila Multidimensional: Iterated Greedy com solução inicial GRASP (C++17)

DCC136 – Inteligência Computacional – UFJF – 2026.3

## Arquivos
| Arquivo | Conteúdo |
|---|---|
| `instancia.hpp` | leitura das instâncias da OR-Library (mknap1, mknapcb) e dos valores de referência (mkcbres) |
| `solucao.hpp` | vetor binário, consumo incremental dos recursos, verificação independente de viabilidade |
| `grasp.hpp` | construção gulosa randomizada (RCL por limiar com parâmetro alpha) |
| `busca_local.hpp` | vizinhanças: inserir, trocar 1 por 1, trocar 1 por 2 |
| `iterated_greedy.hpp` | GRASP inicial + Iterated Greedy (destruição, reconstrução, busca local, aceitação) |
| `experimentos.hpp` | CSV, resumo por instância e teste de Wilcoxon pareado |
| `main.cpp` | linha de comando (calibrar, experimento, resumo, execução avulsa) |

## Compilar
```
g++ -O2 -std=c++17 -o mkp_ig main.cpp
```
(com o Visual Studio / MSVC: `cl /O2 /EHsc /std:c++17 /Fe:mkp_ig.exe main.cpp`)

## Usar (no Windows, `.\mkp_ig`; no Linux, `./mkp_ig`)
A pasta das instâncias deve conter `mknapcb1.txt` ... `mknapcb9.txt` e `mkcbres.txt`.

1. Calibragem (problemas 2, 12 e 22 dos arquivos 2, 5 e 9; 27 combinações alpha x d x ...):
   ```
   .\mkp_ig calibrar instancias
   ```
   Imprime o gap médio de cada combinação de alpha e d e indica a melhor. Dados em `calibracao.csv`.
2. Experimento final (problemas 1, 11 e 21 dos 9 arquivos, 10 sementes, 20 s):
   ```
   .\mkp_ig experimento instancias --alpha 0.3 --d 0.1
   ```
   Grava `resultados.csv`, `resumo.csv` e imprime o resumo, o gap global e o teste de Wilcoxon
   (lucro final x lucro inicial do GRASP).
3. Se o experimento for interrompido, o `resultados.csv` já tem as linhas feitas até ali:
   ```
   .\mkp_ig resumo resultados.csv
   ```
4. Execução avulsa: `.\mkp_ig instancias/mknapcb1.txt 1 --sementes 1-3 --tempo 5 --ref instancias/mkcbres.txt`

Opções: `--tempo`, `--sementes`, `--alpha`, `--d`, `--grasp-iter`, `--temp`, `--arquivos`, `--problemas`,
`--alphas`, `--ds` (calibragem), `--saida`, `--resumo`. Veja o comentário no início de `main.cpp`.

## Observações
- A coluna `viavel` do CSV vem de uma verificação independente (recalcula consumo e lucro a partir de x) e deve ser 1.
- Gap negativo significa solução melhor que a referência do mkcbres (Chu e Beasley, 1998).
- O critério de parada é por tempo real, então o número de iterações varia com a máquina.
  Evite usar o computador para outras tarefas pesadas durante as execuções.
