#pragma once
#include "Grafo.h"
#include <random>
#include <string>
#include <vector>

struct Estadisticas {
    long long suma = 0, alcanzables = 0, noAlcanzables = 0;
    void agregar(int distancia) {
        if (distancia < 0) ++noAlcanzables;
        else { suma += distancia; ++alcanzables; }
    }
    double media() const {
        return alcanzables ? (double)suma / alcanzables : -1;
    }
    double porcentajeAlcanzable() const {
        auto total = alcanzables + noAlcanzables;
        return total ? 100.0 * alcanzables / total : -1;
    }
};

void estudiarProximidad(const Grafo& G, const std::vector<int>& origenes,
                        const std::vector<int>& destinosA, const std::vector<int>& destinosB,
                        Estadisticas& misma, Estadisticas& diferente);
std::vector<int> muestra(std::vector<int> ids, std::size_t cantidad, std::mt19937& generador);
void mostrarEstadisticas(const std::string& etiqueta, const Estadisticas& e);
