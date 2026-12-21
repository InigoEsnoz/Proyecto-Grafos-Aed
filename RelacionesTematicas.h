#pragma once
#include "Grafo.h"
#include <vector>
using Matriz = std::vector<std::vector<double>>;
using Conteos = std::vector<std::vector<long long>>;

Conteos construirGrafoCategorias(const Grafo& G,
                                 const std::vector<std::vector<int>>& categoriasArticulo, int n);
Matriz normalizarGrafo(const Conteos& C,
                       const std::vector<std::vector<int>>& categoriasArticulo);

// Medidas sobre el subgrafo de categorias seleccionadas, sin bucles.
// Los resultados estan ordenados por vecinos distintos, luego por fuerza.
struct GradoCategoria {
    int indice;
    int entrada;
    int salida;
    int vecinos;
    double centralidad;
    double gradoPonderado;
    int puestoGrado;
    int puestoPonderado;
};

std::vector<GradoCategoria> calcularGrados(const Matriz& R);
