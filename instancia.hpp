#pragma once
// Leitura das instâncias da OR-Library (formato mknap1 / mknapcb) e dos valores de referência (mkcbres).
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Instancia {
    int n = 0;                     // número de itens
    int m = 0;                     // número de recursos (restrições)
    double otimoArquivo = 0;       // valor na 1ª linha do problema (0 = indisponível)
    std::vector<double> lucro;     // p[j]
    std::vector<double> peso;      // r(i,j) guardado como peso[j*m + i] (por item, melhora o cache)
    std::vector<double> cap;       // b[i]
    std::vector<double> eficiencia;  // e[j] = p[j] / sum_i (r(i,j) / b[i])

    double r(int i, int j) const { return peso[(size_t)j * m + i]; }
};

// Lê o problema de número `indice` (1..K) de um arquivo no formato da OR-Library.
inline Instancia lerInstancia(const std::string& arquivo, int indice) {
    std::ifstream f(arquivo);
    if (!f) throw std::runtime_error("nao foi possivel abrir " + arquivo);

    int K = 0;
    f >> K;
    if (indice < 1 || indice > K)
        throw std::runtime_error("indice de problema invalido (o arquivo tem " + std::to_string(K) + " problemas)");

    Instancia inst;
    for (int k = 1; k <= indice; k++) {
        Instancia t;
        f >> t.n >> t.m >> t.otimoArquivo;
        t.lucro.resize(t.n);
        t.peso.resize((size_t)t.n * t.m);
        t.cap.resize(t.m);
        for (int j = 0; j < t.n; j++) f >> t.lucro[j];
        for (int i = 0; i < t.m; i++)
            for (int j = 0; j < t.n; j++) f >> t.peso[(size_t)j * t.m + i];
        for (int i = 0; i < t.m; i++) f >> t.cap[i];
        if (!f) throw std::runtime_error("erro de leitura em " + arquivo);
        if (k == indice) inst = std::move(t);
    }

    // Eficiência: lucro dividido pelo consumo normalizado dos recursos.
    inst.eficiencia.resize(inst.n);
    for (int j = 0; j < inst.n; j++) {
        double consumo = 0;
        for (int i = 0; i < inst.m; i++)
            if (inst.cap[i] > 0) consumo += inst.r(i, j) / inst.cap[i];
        inst.eficiencia[j] = consumo > 0 ? inst.lucro[j] / consumo : inst.lucro[j] * 1e9;
    }
    return inst;
}

// Procura em mkcbres.txt a melhor solução da literatura do problema "m.n-xx" (primeira tabela do arquivo).
// Retorna 0 se não encontrar.
inline double lerReferencia(const std::string& arquivoRes, int m, int n, int indice) {
    char chave[64];
    std::snprintf(chave, sizeof(chave), "%d.%d-%02d", m, n, indice - 1);
    std::ifstream f(arquivoRes);
    if (!f) return 0;
    std::string linha;
    while (std::getline(f, linha)) {
        std::istringstream ss(linha);
        std::string nome;
        double valor;
        if ((ss >> nome >> valor) && nome == chave) return valor;
    }
    return 0;
}
