#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

// TAD grafo dirigido, sin pesos, mediante listas de adyacencia.
class Grafo {
    std::vector<std::vector<int>> adyacentes;
    std::size_t aristas = 0;
public:
    explicit Grafo(std::size_t n = 0);
    std::size_t size() const;
    std::size_t numAristas() const;
    // Se presupone que los pares de vertices del dataset son unicos.
    void insertarArista(int origen, int destino);
    const std::vector<int>& operator[](int v) const;
};

struct Dataset {
    Grafo G;
    std::vector<std::string> articulos, categorias;
    std::unordered_map<std::string,int> idArticulo, idCategoria;
    std::vector<std::vector<int>> categoriasArticulo, articulosCategoria;
};

std::vector<std::string> leerCSV(const std::string& linea);
Dataset cargarDataset(const std::string& carpeta);
