#include "NumeroMinimoClics.h"
#include <algorithm>
#include <queue>
#include <stdexcept>
using namespace std;

// BFS (diapositivas 22-26) y padres (49-51).
// t = -1 recorre todo el grafo; P registra los predecesores si se solicita.
vector<int> BFS_distancias(const Grafo& G, int s, int t,
                           vector<int>* P) {
    if (s < 0 || s >= (int)G.size() || t < -1 || t >= (int)G.size())
        throw out_of_range("Articulo inexistente");
    vector<bool> visitado(G.size(), false);
    vector<int> D(G.size(), -1);
    queue<int> cola;
    if (P) { P->assign(G.size(), -1); (*P)[s] = s; }
    cola.push(s);
    visitado[s] = true;
    D[s] = 0;
    while (!cola.empty()) {
        int v = cola.front(); cola.pop();
        if (v == t) break;
        for (int u : G[v]) {
            if (!visitado[u]) {
                visitado[u] = true;
                D[u] = D[v] + 1;
                if (P) (*P)[u] = v;
                cola.push(u);
            }
        }
    }
    return D;
}

int BFS(const Grafo& G, int s, int t, vector<int>& P) {
    if (t < 0) throw out_of_range("Destino inexistente");
    return BFS_distancias(G, s, t, &P)[t];
}

vector<int> recuperarCamino(const vector<int>& P, int t) {
    if (t < 0 || t >= (int)P.size() || P[t] == -1) return {};
    vector<int> camino{t};
    for (int v = t; v != P[v]; ) {
        v = P[v];
        camino.push_back(v);
    }
    reverse(camino.begin(), camino.end());
    return camino;
}
