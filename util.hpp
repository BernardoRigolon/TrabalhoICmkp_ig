#pragma once
// Utilidades: relógio para o critério de parada por tempo e tolerância numérica.
#include <chrono>

constexpr double EPS = 1e-7;  // tolerância para comparações de lucro e de capacidade

struct Relogio {
    std::chrono::steady_clock::time_point inicio;
    double limite;  // segundos

    explicit Relogio(double lim) : inicio(std::chrono::steady_clock::now()), limite(lim) {}

    double agora() const {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count();
    }
    bool estourou() const { return agora() >= limite; }
};
