#include "Grafo.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
using namespace std;

Grafo::Grafo(size_t n) : adyacentes(n) {}
size_t Grafo::size() const { return adyacentes.size(); }
size_t Grafo::numAristas() const { return aristas; }
const vector<int>& Grafo::operator[](int v) const { return adyacentes.at(v); }
void Grafo::insertarArista(int origen, int destino) {
    if (origen < 0 || destino < 0 || (size_t)origen >= size() || (size_t)destino >= size())
        throw out_of_range("Vertice inexistente");
    adyacentes[origen].push_back(destino);
    ++aristas;
}

// Lectura de los CSV generados por Python (titulos con comas, comillas y UTF-8).
vector<string> leerCSV(const string& linea) {
    vector<string> campos;
    string campo;
    bool comillas = false;
    for (size_t i = 0; i < linea.size(); ++i) {
        char c = linea[i];
        if (c == '"') {
            if (comillas && i + 1 < linea.size() && linea[i+1] == '"') {
                campo += '"'; ++i;
            } else comillas = !comillas;
        } else if (c == ',' && !comillas) {
            campos.push_back(campo); campo.clear();
        } else if (c != '\r' || comillas) campo += c;
    }
    if (comillas) throw runtime_error("CSV: comillas sin cerrar");
    campos.push_back(campo);
    return campos;
}
ifstream abrir(const string& ruta) {
    ifstream f(ruta);
    if (!f) throw runtime_error("No se puede abrir: " + ruta);
    return f;
}

Dataset cargarDataset(const string& carpeta) {
    Dataset d;
    string linea;
    auto a = abrir(carpeta + "/articulos.csv");
    getline(a, linea);
    while (getline(a, linea)) {
        auto c = leerCSV(linea);
        if (c.size() != 3 || stoi(c[0]) != (int)d.articulos.size())
            throw runtime_error("Identificadores de articulos no consecutivos");
        d.idArticulo.emplace(c[1], (int)d.articulos.size());
        d.articulos.push_back(c[1]);
    }
    if (d.articulos.empty()) throw runtime_error("Dataset sin articulos");
    d.G = Grafo(d.articulos.size());
    d.categoriasArticulo.resize(d.articulos.size());
    auto e = abrir(carpeta + "/enlaces.csv");
    getline(e, linea);
    while (getline(e, linea)) {
        auto c = leerCSV(linea);
        if (c.size() != 2) throw runtime_error("Arista incorrecta");
        int u = stoi(c[0]), v = stoi(c[1]);
        if (u < 0 || v < 0 || u >= (int)d.G.size() || v >= (int)d.G.size())
            throw runtime_error("Arista con identificador fuera de rango");
        d.G.insertarArista(u,v);
    }
    auto f = abrir(carpeta + "/categorias.csv");
    getline(f, linea);
    while (getline(f, linea)) {
        auto c = leerCSV(linea);
        if (c.size() != 2) throw runtime_error("Categoria incorrecta");
        int u = stoi(c[0]);
        if (u < 0 || u >= (int)d.G.size())
            throw runtime_error("Articulo de categoria fuera de rango");
        auto resultado = d.idCategoria.emplace(c[1], (int)d.categorias.size());
        auto it = resultado.first;
        bool nuevo = resultado.second;
        if (nuevo) {
            d.categorias.push_back(c[1]);
            d.articulosCategoria.emplace_back();
        }
        d.categoriasArticulo[u].push_back(it->second);
    }
    // Eliminar pertenencias repetidas antes de contar relaciones.
    for (int u = 0; u < (int)d.G.size(); ++u) {
        auto& cs = d.categoriasArticulo[u];
        sort(cs.begin(), cs.end());
        cs.erase(unique(cs.begin(), cs.end()), cs.end());
        for (int c : cs) d.articulosCategoria[c].push_back(u);
    }
    return d;
}
