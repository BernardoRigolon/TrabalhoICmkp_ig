#pragma once
// Registro de execuções, leitura/escrita de CSV, resumo por instância e teste de Wilcoxon pareado.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "iterated_greedy.hpp"

struct Registro {
    std::string instancia;
    int problema = 0, n = 0, m = 0, semente = 0, graspIter = 0;
    double alpha = 0, d = 0, temp = 0, tempoLimite = 0;
    double lucroInicial = 0, lucroFinal = 0, tempoMelhor = 0, tempoTotal = 0;
    long long iteracoes = 0;
    double referencia = 0;  // 0 = indisponível (NA)
    bool viavel = true;

    bool temRef() const { return referencia > 0; }
    double gap() const { return 100.0 * (referencia - lucroFinal) / referencia; }
};

inline std::string fmt(double v, int casas) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", casas, v);
    return buf;
}

inline const char* cabecalhoCsv() {
    return "instancia,problema,n,m,semente,alpha,d,grasp_iter,temp,tempo_limite,lucro_inicial,lucro_final,"
           "tempo_melhor,tempo_total,iteracoes,referencia,gap_pct,viavel";
}

inline void escreverRegistro(std::ostream& out, const Registro& r) {
    out << r.instancia << ',' << r.problema << ',' << r.n << ',' << r.m << ',' << r.semente << ',' << r.alpha << ','
        << r.d << ',' << r.graspIter << ',' << r.temp << ',' << r.tempoLimite << ',' << fmt(r.lucroInicial, 2) << ','
        << fmt(r.lucroFinal, 2) << ',' << fmt(r.tempoMelhor, 3) << ',' << fmt(r.tempoTotal, 3) << ',' << r.iteracoes
        << ',' << (r.temRef() ? fmt(r.referencia, 2) : "NA") << ',' << (r.temRef() ? fmt(r.gap(), 4) : "NA") << ','
        << (r.viavel ? 1 : 0) << std::endl;  // std::endl descarrega o buffer: nada se perde se interromper
}

inline std::vector<Registro> lerCsv(const std::string& arquivo) {
    std::ifstream f(arquivo);
    if (!f) throw std::runtime_error("nao foi possivel abrir " + arquivo);
    std::vector<Registro> regs;
    std::string linha;
    std::getline(f, linha);  // cabeçalho
    while (std::getline(f, linha)) {
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        if (linha.empty()) continue;
        std::vector<std::string> c;
        std::stringstream ss(linha);
        std::string tok;
        while (std::getline(ss, tok, ',')) c.push_back(tok);
        if (c.size() < 18) continue;
        Registro r;
        r.instancia = c[0];
        r.problema = std::stoi(c[1]);
        r.n = std::stoi(c[2]);
        r.m = std::stoi(c[3]);
        r.semente = std::stoi(c[4]);
        r.alpha = std::stod(c[5]);
        r.d = std::stod(c[6]);
        r.graspIter = std::stoi(c[7]);
        r.temp = std::stod(c[8]);
        r.tempoLimite = std::stod(c[9]);
        r.lucroInicial = std::stod(c[10]);
        r.lucroFinal = std::stod(c[11]);
        r.tempoMelhor = std::stod(c[12]);
        r.tempoTotal = std::stod(c[13]);
        r.iteracoes = std::stoll(c[14]);
        r.referencia = (c[15] == "NA") ? 0 : std::stod(c[15]);
        r.viavel = (c[17] == "1");
        regs.push_back(r);
    }
    return regs;
}

// Roda o IG em um problema com uma semente e devolve o registro (já com verificação independente de viabilidade).
inline Registro executarUma(const Instancia& I, const std::string& nomeInstancia, int problema, const ParametrosIG& par,
                            double referencia) {
    ResultadoIG res = executarIG(I, par);
    double recalculado = 0;
    bool viavel = verificarViabilidade(I, res.x, recalculado) && std::fabs(recalculado - res.lucroFinal) < 1e-6;

    Registro r;
    r.instancia = nomeInstancia;
    r.problema = problema;
    r.n = I.n;
    r.m = I.m;
    r.semente = (int)par.semente;
    r.graspIter = par.iterGrasp;
    r.alpha = par.alpha;
    r.d = par.dFrac;
    r.temp = par.tp;
    r.tempoLimite = par.tempoLimite;
    r.lucroInicial = res.lucroInicial;
    r.lucroFinal = res.lucroFinal;
    r.tempoMelhor = res.tempoMelhor;
    r.tempoTotal = res.tempoTotal;
    r.iteracoes = res.iteracoes;
    r.referencia = referencia;
    r.viavel = viavel;
    return r;
}

// ---------------------------------------------------------------------------------------------
// Teste de Wilcoxon dos postos com sinais (pareado), aproximação normal com correção de empates.
struct ResultadoWilcoxon {
    int n = 0;  // pares com diferença diferente de zero
    double wMais = 0, wMenos = 0, z = 0, p = 1;
};

inline ResultadoWilcoxon wilcoxonPareado(const std::vector<double>& dif) {
    std::vector<double> a;
    for (double v : dif)
        if (std::fabs(v) > 1e-9) a.push_back(v);
    ResultadoWilcoxon w;
    w.n = (int)a.size();
    if (w.n < 10) return w;
    std::sort(a.begin(), a.end(), [](double x, double y) { return std::fabs(x) < std::fabs(y); });
    double empates = 0;
    for (size_t i = 0; i < a.size();) {
        size_t j = i;
        while (j < a.size() && std::fabs(std::fabs(a[j]) - std::fabs(a[i])) < 1e-9) j++;
        double posto = (i + 1 + j) / 2.0;  // posto médio do grupo de empatados
        for (size_t k = i; k < j; k++) (a[k] > 0 ? w.wMais : w.wMenos) += posto;
        double t = (double)(j - i);
        empates += t * t * t - t;
        i = j;
    }
    double n = w.n;
    double mu = n * (n + 1) / 4.0;
    double var = n * (n + 1) * (2 * n + 1) / 24.0 - empates / 48.0;
    w.z = (w.wMais - mu) / std::sqrt(var);
    w.p = std::erfc(std::fabs(w.z) / std::sqrt(2.0));
    return w;
}

// ---------------------------------------------------------------------------------------------
// Resumo por instância (todas as sementes) + estatísticas gerais. Escreve `arquivoSaida` em CSV.
inline void resumir(const std::string& arquivoCsv, const std::string& arquivoSaida) {
    std::vector<Registro> regs = lerCsv(arquivoCsv);
    if (regs.empty()) throw std::runtime_error("nenhum registro em " + arquivoCsv);

    std::map<std::pair<std::string, int>, std::vector<const Registro*>> grupos;
    for (const Registro& r : regs) grupos[{r.instancia, r.problema}].push_back(&r);

    std::ofstream out(arquivoSaida);
    out << "instancia,problema,n,m,execucoes,melhor,media,desvio,gap_medio_pct,gap_melhor_pct,vezes_melhor,"
           "lucro_inicial_medio,tempo_melhor_medio_s,iteracoes_media,referencia,solucoes_inviaveis\n";

    double somaGapMedio = 0;
    int comRef = 0, inviaveis = 0;
    std::cout << "\n" << "instancia  prob   n   m   melhor    media   desvio  gap_med%  gap_melhor%  #melhor\n";
    for (auto& [chave, v] : grupos) {
        int c = (int)v.size();
        double soma = 0, melhor = -1, ini = 0, tm = 0, it = 0;
        int inv = 0;
        for (const Registro* r : v) {
            soma += r->lucroFinal;
            ini += r->lucroInicial;
            tm += r->tempoMelhor;
            it += (double)r->iteracoes;
            melhor = std::max(melhor, r->lucroFinal);
            if (!r->viavel) inv++;
        }
        double mu = soma / c, ss = 0;
        int hit = 0;
        for (const Registro* r : v) {
            ss += (r->lucroFinal - mu) * (r->lucroFinal - mu);
            if (r->lucroFinal >= melhor - 1e-6) hit++;
        }
        double sd = c > 1 ? std::sqrt(ss / (c - 1)) : 0;
        const Registro& p = *v[0];
        std::string gm = "NA", gb = "NA";
        if (p.temRef()) {
            double g1 = 100.0 * (p.referencia - mu) / p.referencia;
            double g2 = 100.0 * (p.referencia - melhor) / p.referencia;
            gm = fmt(g1, 4);
            gb = fmt(g2, 4);
            somaGapMedio += g1;
            comRef++;
        }
        inviaveis += inv;
        out << chave.first << ',' << chave.second << ',' << p.n << ',' << p.m << ',' << c << ',' << fmt(melhor, 2) << ','
            << fmt(mu, 2) << ',' << fmt(sd, 2) << ',' << gm << ',' << gb << ',' << hit << ',' << fmt(ini / c, 2) << ','
            << fmt(tm / c, 3) << ',' << fmt(it / c, 0) << ',' << (p.temRef() ? fmt(p.referencia, 2) : "NA") << ',' << inv
            << "\n";
        char linha[256];
        std::snprintf(linha, sizeof(linha), "%-10s %4d %4d %3d %9.0f %9.1f %7.1f %9s %12s %5d/%d\n", chave.first.c_str(),
                      chave.second, p.n, p.m, melhor, mu, sd, gm.c_str(), gb.c_str(), hit, c);
        std::cout << linha;
    }

    std::cout << "\nExecucoes: " << regs.size() << " | solucoes inviaveis: " << inviaveis << "\n";
    if (comRef > 0) std::cout << "Gap medio global em relacao a referencia: " << fmt(somaGapMedio / comRef, 4) << "%\n";

    std::vector<double> dif;
    double somaMelhoria = 0;
    for (const Registro& r : regs) {
        dif.push_back(r.lucroFinal - r.lucroInicial);
        if (r.lucroInicial > 0) somaMelhoria += 100.0 * (r.lucroFinal - r.lucroInicial) / r.lucroInicial;
    }
    ResultadoWilcoxon w = wilcoxonPareado(dif);
    std::cout << "Melhoria media do IG sobre a solucao inicial (GRASP): " << fmt(somaMelhoria / regs.size(), 4) << "%\n";
    if (w.n >= 10)
        std::cout << "Wilcoxon pareado (lucro final x lucro inicial): n=" << w.n << ", W+=" << fmt(w.wMais, 1)
                  << ", W-=" << fmt(w.wMenos, 1) << ", z=" << fmt(w.z, 3) << ", p=" << w.p << "\n";
    else
        std::cout << "Wilcoxon: poucos pares com diferenca (n=" << w.n << ")\n";
    std::cout << "Resumo por instancia salvo em " << arquivoSaida << "\n";
}
