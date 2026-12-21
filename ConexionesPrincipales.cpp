#include "ConexionesPrincipales.h"
#include <limits>
using namespace std;

// Prim (diapositivas 36-39). Se simetrizan las densidades dirigidas
// y se usa coste = 1 - intensidad. Si no es conexo, devuelve un bosque.
vector<int> Prim(const Matriz& R) {
    int n = (int)R.size();
    const double INF = numeric_limits<double>::infinity();
    vector<double> key(n, INF);
    vector<int> parent(n, -1);
    vector<bool> inMST(n, false);
    for (int raiz=0; raiz<n; ++raiz) {
        if (inMST[raiz]) continue;
        key[raiz] = 0;
        while (true) {
            int u = -1;
            for (int v=0; v<n; ++v)
                if (!inMST[v] && key[v] < INF &&
                    (u == -1 || key[v] < key[u])) u = v;
            if (u == -1) break;
            inMST[u] = true;
            for (int v=0; v<n; ++v) {
                double intensidad=(R[u][v]+R[v][u])/2;
                if (!inMST[v] && intensidad > 0 && 1-intensidad < key[v]) {
                    key[v]=1-intensidad;
                    parent[v]=u;
                }
            }
        }
    }
    return parent;
}
