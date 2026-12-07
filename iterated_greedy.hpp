#pragma once
// Iterated Greedy (destruição + reconstrução gulosa randomizada + busca local) com solução inicial via GRASP.
#include <algorithm>
#include <cmath>
#include <random>
#include "busca_local.hpp"
#include "grasp.hpp"

struct ParametrosIG {
    double tempoLimite = 20.0;  // segundos por execução
    double alpha = 0.2;         // parâmetro da RCL (GRASP e reconstrução)
    double dFrac = 0.05;        // fração dos itens escolhidos removida na destruição (mínimo 1 item)
    int iterGrasp = 10;         // construções GRASP para a solução inicial
    double tp = 0.4;            // temperatura do critério de aceitação: T = tp * (média dos lucros) / 10
    unsigned semente = 1;
};

struct ResultadoIG {
    double lucroInicial = 0;    // melhor solução da fase GRASP
    double lucroFinal = 0;      // melhor solução do IG
    double tempoMelhor = 0;     // instante em que a melhor solução foi encontrada
    double tempoTotal = 0;
    long long iteracoes = 0;    // iterações do IG
    std::vector<char> x;        // melhor solução (vetor binário)
};

inline ResultadoIG executarIG(const Instancia& I, const ParametrosIG& par) {
    std::mt19937 rng(par.semente);
    Relogio rel(par.tempoLimite);
    ResultadoIG res;

    // Fase 1: GRASP gera a solução inicial (construção randomizada + busca local, repetidas).
    Solucao melhor(I);
    bool temMelhor = false;
    for (int it = 0; it < par.iterGrasp; it++) {
        Solucao s(I);
        construirGulosoRandomizado(s, par.alpha, rng);
        buscaLocal(s, rng, rel);
        if (!temMelhor || s.lucro > melhor.lucro) {
            melhor = s;
            temMelhor = true;
        }
        if (rel.estourou()) break;
    }
    res.lucroInicial = melhor.lucro;
    res.tempoMelhor = rel.agora();

    // Fase 2: Iterated Greedy.
    double somaLucros = 0;
    for (double p : I.lucro) somaLucros += p;
    const double T = par.tp * (somaLucros / I.n) / 10.0;
    std::uniform_real_distribution<double> uni(0.0, 1.0);

    Solucao atual = melhor;
    while (!rel.estourou()) {
        Solucao cand = atual;

        // Destruição: remove d itens escolhidos aleatoriamente entre os selecionados.
        int d = std::max(1, (int)std::lround(par.dFrac * cand.dentro.size()));
        d = std::min(d, (int)cand.dentro.size());
        for (int t = 0; t < d; t++) {
            int idx = (int)(rng() % cand.dentro.size());
            cand.remover(cand.dentro[idx]);
        }

        // Reconstrução gulosa randomizada + busca local.
        construirGulosoRandomizado(cand, par.alpha, rng);
        buscaLocal(cand, rng, rel);

        // Critério de aceitação: aceita se não piora; se piora, aceita com probabilidade exp(delta / T).
        double delta = cand.lucro - atual.lucro;
        if (delta >= -EPS || uni(rng) < std::exp(delta / T)) atual = cand;

        if (atual.lucro > melhor.lucro + EPS) {
            melhor = atual;
            res.tempoMelhor = rel.agora();
        }
        res.iteracoes++;
    }

    res.lucroFinal = melhor.lucro;
    res.tempoTotal = rel.agora();
    res.x = melhor.x;
    return res;
}
