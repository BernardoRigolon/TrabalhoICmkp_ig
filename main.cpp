// Mochila Multidimensional: Iterated Greedy com solução inicial GRASP.
// DCC136 - Inteligência Computacional - UFJF
//
// Compilar:   g++ -O2 -std=c++17 -o mkp_ig main.cpp
//
// Modos de uso (opções com valor padrão entre parênteses):
//
//  1) Calibragem de alpha e d (usa os problemas 2, 12 e 22 dos arquivos 2, 5 e 9):
//       mkp_ig calibrar <pasta_instancias> [--tempo 5] [--sementes 1-3] [--alphas 0.1,0.3,0.5]
//                       [--ds 0.05,0.1,0.2] [--arquivos 2,5,9] [--problemas 2,12,22] [--saida calibracao.csv]
//
//  2) Experimento final (problemas 1, 11 e 21 dos arquivos mknapcb1..9) + resumo automatico:
//       mkp_ig experimento <pasta_instancias> [--alpha 0.3] [--d 0.1] [--tempo 20] [--sementes 1-10]
//                          [--arquivos 1-9] [--problemas 1,11,21] [--saida resultados.csv]
//
//  3) Resumo de um CSV de resultados (se o experimento for interrompido):
//       mkp_ig resumo <resultados.csv> [--saida resumo.csv]
//
//  4) Execucao avulsa de problemas de um arquivo:
//       mkp_ig <arquivo.txt> <problemas> [--sementes 1] [--tempo 20] [--alpha 0.2] [--d 0.05]
//              [--grasp-iter 10] [--temp 0.4] [--ref mkcbres.txt]
//
// A <pasta_instancias> deve conter mknapcb1.txt ... mknapcb9.txt e mkcbres.txt.
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "experimentos.hpp"

static std::vector<int> lerListaInt(const std::string& s) {
    std::vector<int> r;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        size_t p = tok.find('-');
        if (p == std::string::npos) {
            r.push_back(std::stoi(tok));
        } else {
            int a = std::stoi(tok.substr(0, p)), b = std::stoi(tok.substr(p + 1));
            for (int v = a; v <= b; v++) r.push_back(v);
        }
    }
    return r;
}

static std::vector<double> lerListaDouble(const std::string& s) {
    std::vector<double> r;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ',')) r.push_back(std::stod(tok));
    return r;
}

static std::string nomeBase(const std::string& caminho) {
    size_t p = caminho.find_last_of("/\\");
    std::string nome = (p == std::string::npos) ? caminho : caminho.substr(p + 1);
    size_t q = nome.find_last_of('.');
    return q == std::string::npos ? nome : nome.substr(0, q);
}

static std::string juntar(const std::string& pasta, const std::string& nome) {
    if (pasta.empty()) return nome;
    char fim = pasta.back();
    return (fim == '/' || fim == '\\') ? pasta + nome : pasta + "/" + nome;
}

// Opções "--chave valor" (e flags sem valor) a partir de argv[inicio].
struct Opcoes {
    std::map<std::string, std::string> v;
    Opcoes(int argc, char** argv, int inicio) {
        for (int a = inicio; a < argc; a++) {
            std::string op = argv[a];
            if (op.rfind("--", 0) != 0) throw std::runtime_error("argumento inesperado: " + op);
            if (a + 1 >= argc) throw std::runtime_error("falta valor para " + op);
            v[op.substr(2)] = argv[++a];
        }
    }
    std::string str(const std::string& k, const std::string& padrao) const {
        auto it = v.find(k);
        return it == v.end() ? padrao : it->second;
    }
    double num(const std::string& k, double padrao) const {
        auto it = v.find(k);
        return it == v.end() ? padrao : std::stod(it->second);
    }
    int inteiro(const std::string& k, int padrao) const {
        auto it = v.find(k);
        return it == v.end() ? padrao : std::stoi(it->second);
    }
};

static ParametrosIG lerParametros(const Opcoes& o, double alphaPadrao, double dPadrao, double tempoPadrao) {
    ParametrosIG p;
    p.alpha = o.num("alpha", alphaPadrao);
    p.dFrac = o.num("d", dPadrao);
    p.tempoLimite = o.num("tempo", tempoPadrao);
    p.iterGrasp = o.inteiro("grasp-iter", p.iterGrasp);
    p.tp = o.num("temp", p.tp);
    return p;
}

// Roda todas as combinações (problema x semente) de um arquivo, grava no CSV e acumula os registros.
static void rodarArquivo(std::ostream& saida, const std::string& arquivo, const std::vector<int>& problemas,
                         const std::vector<int>& sementes, ParametrosIG par, const std::string& arqRef,
                         std::vector<Registro>* acumulo) {
    const std::string base = nomeBase(arquivo);
    for (int prob : problemas) {
        Instancia I = lerInstancia(arquivo, prob);
        double ref = 0;
        if (!arqRef.empty() && base.rfind("mknapcb", 0) == 0) ref = lerReferencia(arqRef, I.m, I.n, prob);
        if (ref <= 0 && I.otimoArquivo > 0) ref = I.otimoArquivo;
        for (int sem : sementes) {
            par.semente = (unsigned)sem;
            Registro r = executarUma(I, base, prob, par, ref);
            escreverRegistro(saida, r);
            if (acumulo) acumulo->push_back(r);
        }
    }
}

static void modoCalibrar(const std::string& pasta, const Opcoes& o) {
    std::vector<double> alphas = lerListaDouble(o.str("alphas", "0.1,0.3,0.5"));
    std::vector<double> ds = lerListaDouble(o.str("ds", "0.05,0.1,0.2"));
    std::vector<int> arquivos = lerListaInt(o.str("arquivos", "2,5,9"));
    std::vector<int> problemas = lerListaInt(o.str("problemas", "2,12,22"));
    std::vector<int> sementes = lerListaInt(o.str("sementes", "1-3"));
    ParametrosIG par = lerParametros(o, 0.2, 0.05, 5.0);
    std::string saida = o.str("saida", "calibracao.csv");
    std::string arqRef = juntar(pasta, "mkcbres.txt");

    size_t total = alphas.size() * ds.size() * arquivos.size() * problemas.size() * sementes.size();
    std::cerr << "Calibragem: " << total << " execucoes de " << par.tempoLimite << " s (~"
              << (int)(total * par.tempoLimite / 60.0) << " min)\n";

    std::ofstream out(saida);
    if (!out) throw std::runtime_error("nao foi possivel criar " + saida);
    out << cabecalhoCsv() << std::endl;
    std::vector<Registro> regs;
    for (double a : alphas)
        for (double d : ds) {
            par.alpha = a;
            par.dFrac = d;
            for (int f : arquivos)
                rodarArquivo(out, juntar(pasta, "mknapcb" + std::to_string(f) + ".txt"), problemas, sementes, par, arqRef,
                             &regs);
            std::cerr << "alpha=" << a << " d=" << d << " concluido\n";
        }

    // Gap médio por combinação (alpha, d), da melhor para a pior.
    std::map<std::pair<double, double>, std::pair<double, int>> acc;
    for (const Registro& r : regs)
        if (r.temRef()) {
            auto& e = acc[{r.alpha, r.d}];
            e.first += r.gap();
            e.second++;
        }
    std::vector<std::pair<double, std::pair<double, double>>> tabela;
    for (auto& [k, e] : acc) tabela.push_back({e.first / e.second, k});
    std::sort(tabela.begin(), tabela.end());
    std::cout << "\nalpha     d      gap_medio_%\n";
    for (auto& [gap, k] : tabela) std::cout << k.first << "      " << k.second << "     " << fmt(gap, 4) << "\n";
    if (!tabela.empty())
        std::cout << "\nMelhor combinacao: alpha=" << tabela[0].second.first << ", d=" << tabela[0].second.second << "\n";
    std::cout << "Dados brutos em " << saida << "\n";
}

static void modoExperimento(const std::string& pasta, const Opcoes& o) {
    std::vector<int> arquivos = lerListaInt(o.str("arquivos", "1-9"));
    std::vector<int> problemas = lerListaInt(o.str("problemas", "1,11,21"));
    std::vector<int> sementes = lerListaInt(o.str("sementes", "1-10"));
    ParametrosIG par = lerParametros(o, 0.3, 0.1, 20.0);
    std::string saida = o.str("saida", "resultados.csv");
    std::string arqRef = juntar(pasta, "mkcbres.txt");

    size_t total = arquivos.size() * problemas.size() * sementes.size();
    std::cerr << "Experimento: " << total << " execucoes de " << par.tempoLimite << " s (~"
              << (int)(total * par.tempoLimite / 60.0) << " min), alpha=" << par.alpha << ", d=" << par.dFrac << "\n";

    std::ofstream out(saida);
    if (!out) throw std::runtime_error("nao foi possivel criar " + saida);
    out << cabecalhoCsv() << std::endl;
    for (int f : arquivos) {
        rodarArquivo(out, juntar(pasta, "mknapcb" + std::to_string(f) + ".txt"), problemas, sementes, par, arqRef, nullptr);
        std::cerr << "mknapcb" << f << " concluido\n";
    }
    out.close();
    resumir(saida, o.str("resumo", "resumo.csv"));
}

static void modoAvulso(const std::string& arquivo, const std::string& problemas, const Opcoes& o) {
    std::vector<int> sementes = lerListaInt(o.str("sementes", "1"));
    ParametrosIG par = lerParametros(o, 0.2, 0.05, 20.0);
    std::cout << cabecalhoCsv() << std::endl;
    rodarArquivo(std::cout, arquivo, lerListaInt(problemas), sementes, par, o.str("ref", ""), nullptr);
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "uso:\n  " << argv[0] << " calibrar <pasta_instancias> [opcoes]\n  " << argv[0]
                  << " experimento <pasta_instancias> [opcoes]\n  " << argv[0] << " resumo <resultados.csv>\n  "
                  << argv[0] << " <arquivo.txt> <problemas> [opcoes]\n(veja o comentario no inicio de main.cpp)\n";
        return 1;
    }
    try {
        std::string modo = argv[1];
        if (modo == "calibrar") {
            modoCalibrar(argv[2], Opcoes(argc, argv, 3));
        } else if (modo == "experimento") {
            modoExperimento(argv[2], Opcoes(argc, argv, 3));
        } else if (modo == "resumo") {
            Opcoes o(argc, argv, 3);
            resumir(argv[2], o.str("saida", "resumo.csv"));
        } else {
            modoAvulso(argv[1], argv[2], Opcoes(argc, argv, 3));
        }
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
