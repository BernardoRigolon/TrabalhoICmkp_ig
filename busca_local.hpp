#pragma once
// Busca local com três vizinhanças (todas só aceitam movimentos viáveis que aumentam o lucro):
//   1) inserir um item; 2) trocar 1 por 1; 3) trocar 1 por 2.
// Estratégia: primeira melhora entre as vizinhanças (volta para a inserção quando algo melhora).
#include <algorithm>
#include <random>
#include <vector>
#include "solucao.hpp"

// Vizinhança 1: insere todos os itens que ainda cabem (em ordem decrescente de eficiência).
inline bool inserirItens(Solucao& s) {
    const Instancia& I = *s.I;
    std::vector<int> ordem = s.fora;
    std::sort(ordem.begin(), ordem.end(), [&](int a, int b) { return I.eficiencia[a] > I.eficiencia[b]; });
    bool alterou = false;
    for (int j : ordem)
        if (s.cabe(j)) {
            s.adicionar(j);
            alterou = true;
        }
    return alterou;
}

// Vizinhança 2: para cada item i dentro, troca por o melhor item j fora que dê ganho e mantenha a viabilidade.
inline bool trocar11(Solucao& s, std::mt19937& rng, const Relogio& rel) {
    const Instancia& I = *s.I;
    std::vector<int> ordem = s.dentro;
    std::shuffle(ordem.begin(), ordem.end(), rng);
    bool alterou = false;
    for (int i : ordem) {
        if (rel.estourou()) break;
        int melhorJ = -1;
        double melhorGanho = EPS;
        for (int j : s.fora) {
            double ganho = I.lucro[j] - I.lucro[i];
            if (ganho <= melhorGanho) continue;
            bool ok = true;
            for (int k = 0; k < I.m; k++)
                if (s.uso[k] - I.r(k, i) + I.r(k, j) > I.cap[k] + EPS) {
                    ok = false;
                    break;
                }
            if (ok) {
                melhorJ = j;
                melhorGanho = ganho;
            }
        }
        if (melhorJ >= 0) {
            s.remover(i);
            s.adicionar(melhorJ);
            alterou = true;
        }
    }
    return alterou;
}

// Vizinhança 3: para cada item i dentro, troca por o melhor par (a, b) fora que dê ganho e seja viável.
inline bool trocar12(Solucao& s, std::mt19937& rng, const Relogio& rel) {
    const Instancia& I = *s.I;
    std::vector<int> ordem = s.dentro;
    std::shuffle(ordem.begin(), ordem.end(), rng);
    std::vector<double> folga(I.m);
    std::vector<int> L;
    bool alterou = false;

    for (int i : ordem) {
        if (rel.estourou()) break;
        for (int k = 0; k < I.m; k++) folga[k] = I.cap[k] - s.uso[k] + I.r(k, i);

        // Só interessam os itens de fora que cabem sozinhos na folga criada pela saída de i.
        L.clear();
        for (int j : s.fora) {
            bool ok = true;
            for (int k = 0; k < I.m; k++)
                if (I.r(k, j) > folga[k] + EPS) {
                    ok = false;
                    break;
                }
            if (ok) L.push_back(j);
        }
        if (L.size() < 2) continue;
        std::sort(L.begin(), L.end(), [&](int a, int b) { return I.lucro[a] > I.lucro[b]; });

        double melhorGanho = EPS;
        int ba = -1, bb = -1;
        for (size_t a = 0; a + 1 < L.size(); a++) {
            double pa = I.lucro[L[a]];
            if (pa + I.lucro[L[a + 1]] - I.lucro[i] <= melhorGanho) break;  // poda (L está em ordem decrescente)
            for (size_t b = a + 1; b < L.size(); b++) {
                double ganho = pa + I.lucro[L[b]] - I.lucro[i];
                if (ganho <= melhorGanho) break;
                bool ok = true;
                for (int k = 0; k < I.m; k++)
                    if (I.r(k, L[a]) + I.r(k, L[b]) > folga[k] + EPS) {
                        ok = false;
                        break;
                    }
                if (ok) {
                    melhorGanho = ganho;
                    ba = L[a];
                    bb = L[b];
                }
            }
        }
        if (ba >= 0) {
            s.remover(i);
            s.adicionar(ba);
            s.adicionar(bb);
            alterou = true;
        }
    }
    return alterou;
}

inline void buscaLocal(Solucao& s, std::mt19937& rng, const Relogio& rel) {
    while (!rel.estourou()) {
        if (inserirItens(s)) continue;
        if (trocar11(s, rng, rel)) continue;
        if (trocar12(s, rng, rel)) continue;
        break;  // ótimo local em todas as vizinhanças
    }
}
