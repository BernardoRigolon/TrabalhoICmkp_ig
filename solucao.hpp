#pragma once
// Solução: vetor binário x + consumo dos recursos mantido de forma incremental.
#include <numeric>
#include <vector>
#include "instancia.hpp"
#include "util.hpp"

struct Solucao {
    const Instancia* I;
    std::vector<char> x;       // x[j] = 1 se o item j está na mochila
    std::vector<double> uso;   // uso[i] = consumo atual do recurso i
    double lucro = 0;          // valor da função objetivo
    std::vector<int> dentro;   // itens escolhidos
    std::vector<int> fora;     // itens não escolhidos
    std::vector<int> pos;      // posição de cada item dentro de `dentro` ou de `fora`

    explicit Solucao(const Instancia& inst)
        : I(&inst), x(inst.n, 0), uso(inst.m, 0.0), fora(inst.n), pos(inst.n) {
        std::iota(fora.begin(), fora.end(), 0);
        std::iota(pos.begin(), pos.end(), 0);
    }

    // Inserir o item j mantém a viabilidade?
    bool cabe(int j) const {
        for (int i = 0; i < I->m; i++)
            if (uso[i] + I->r(i, j) > I->cap[i] + EPS) return false;
        return true;
    }

    void adicionar(int j) {  // move j de `fora` para `dentro`
        x[j] = 1;
        lucro += I->lucro[j];
        for (int i = 0; i < I->m; i++) uso[i] += I->r(i, j);
        int p = pos[j], ultimo = fora.back();
        fora[p] = ultimo;
        pos[ultimo] = p;
        fora.pop_back();
        pos[j] = (int)dentro.size();
        dentro.push_back(j);
    }

    void remover(int j) {  // move j de `dentro` para `fora`
        x[j] = 0;
        lucro -= I->lucro[j];
        for (int i = 0; i < I->m; i++) uso[i] -= I->r(i, j);
        int p = pos[j], ultimo = dentro.back();
        dentro[p] = ultimo;
        pos[ultimo] = p;
        dentro.pop_back();
        pos[j] = (int)fora.size();
        fora.push_back(j);
    }
};

// Verificação independente: recalcula lucro e consumo a partir de x e confere todas as restrições.
inline bool verificarViabilidade(const Instancia& I, const std::vector<char>& x, double& lucroRecalculado) {
    std::vector<double> uso(I.m, 0.0);
    lucroRecalculado = 0;
    for (int j = 0; j < I.n; j++)
        if (x[j]) {
            lucroRecalculado += I.lucro[j];
            for (int i = 0; i < I.m; i++) uso[i] += I.r(i, j);
        }
    for (int i = 0; i < I.m; i++)
        if (uso[i] > I.cap[i] + 1e-6) return false;
    return true;
}
