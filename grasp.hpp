#pragma once
// Construção gulosa randomizada (GRASP): a cada passo sorteia um item da lista restrita de candidatos (RCL).
// Usada na solução inicial e também na reconstrução do Iterated Greedy.
#include <algorithm>
#include <limits>
#include <random>
#include <vector>
#include "solucao.hpp"

// Completa a solução `s` (que pode estar vazia ou parcial) com itens viáveis.
// alpha = 0: guloso puro; alpha = 1: totalmente aleatório entre os itens viáveis.
inline void construirGulosoRandomizado(Solucao& s, double alpha, std::mt19937& rng) {
    const Instancia& I = *s.I;
    std::vector<int> cand(s.fora.begin(), s.fora.end());
    std::vector<int> rcl;

    while (true) {
        // Mantém só os candidatos viáveis: como o consumo só cresce, quem não cabe agora não cabe depois.
        double emax = -std::numeric_limits<double>::infinity();
        double emin = std::numeric_limits<double>::infinity();
        size_t w = 0;
        for (size_t k = 0; k < cand.size(); k++) {
            int j = cand[k];
            if (s.cabe(j)) {
                cand[w++] = j;
                emax = std::max(emax, I.eficiencia[j]);
                emin = std::min(emin, I.eficiencia[j]);
            }
        }
        cand.resize(w);
        if (cand.empty()) break;

        // RCL: itens viáveis com eficiência >= emax - alpha * (emax - emin)
        double limiar = emax - alpha * (emax - emin);
        rcl.clear();
        for (size_t k = 0; k < cand.size(); k++)
            if (I.eficiencia[cand[k]] >= limiar - 1e-12) rcl.push_back((int)k);

        size_t escolhido = rcl[rng() % rcl.size()];
        s.adicionar(cand[escolhido]);
        cand[escolhido] = cand.back();
        cand.pop_back();
    }
}
