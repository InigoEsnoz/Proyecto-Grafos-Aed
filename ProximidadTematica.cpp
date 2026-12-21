#include "ProximidadTematica.h"
#include "NumeroMinimoClics.h"
#include <algorithm>
#include <iostream>
using namespace std;

// Una BFS completa por origen; se compara la distancia a ambos grupos.
void estudiarProximidad(const Grafo& G, const vector<int>& origenes,
                        const vector<int>& destinosA, const vector<int>& destinosB,
                        Estadisticas& misma, Estadisticas& diferente) {
    for (int s : origenes) {
        auto D = BFS_distancias(G, s);
        for (int t : destinosA) if (s != t) misma.agregar(D[t]);
        for (int t : destinosB) if (s != t) diferente.agregar(D[t]);
    }
}

vector<int> muestra(vector<int> ids, size_t cantidad, mt19937& generador) {
    shuffle(ids.begin(), ids.end(), generador);
    ids.resize(min(cantidad, ids.size()));
    return ids;
}

void mostrarEstadisticas(const string& etiqueta, const Estadisticas& e) {
    cout << etiqueta << ": media (clics)=";
    if (e.alcanzables) cout << e.media(); else cout << "N/D";
    cout << ", alcanzables=" << e.alcanzables
         << ", no alcanzables=" << e.noAlcanzables;
    if (e.porcentajeAlcanzable() >= 0)
        cout << ", porcentaje=" << e.porcentajeAlcanzable() << "%";
    cout << '\n';
}
