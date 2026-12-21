#include "RelacionesTematicas.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <stdexcept>
using namespace std;

// Grafo dirigido de categorias; pesos por numero de hipervinculos.
// Las categorias seleccionadas se renumeran 0..n-1.
Conteos construirGrafoCategorias(const Grafo& G,
                                 const vector<vector<int>>& categoriasArticulo,
                                 int n) {
    Conteos C(n, vector<long long>(n, 0));
    for (int v = 0; v < (int)G.size(); ++v)
        for (int u : G[v])
            for (int i : categoriasArticulo[v])
                for (int j : categoriasArticulo[u])
                    if (i != j) ++C[i][j];
    return C;
}

Matriz normalizarGrafo(const Conteos& C,
                       const vector<vector<int>>& categoriasArticulo) {
    int n = (int)C.size();
    vector<long long> N(n, 0);
    Conteos S(n, vector<long long>(n, 0));
    for (const auto& cs : categoriasArticulo)
        for (int i : cs) {
            ++N[i];
            for (int j : cs) ++S[i][j];
        }
    Matriz R(n, vector<double>(n, 0));
    for (int i=0; i<n; ++i)
        for (int j=0; j<n; ++j) {
            double posibles = (double)N[i]*N[j] - S[i][j];
            if (i != j && posibles > 0) R[i][j] = C[i][j]/posibles;
        }
    return R;
}

vector<GradoCategoria> calcularGrados(const Matriz& R) {
    const int n = (int)R.size();
    for (const auto& fila : R)
        if ((int)fila.size() != n)
            throw invalid_argument("La matriz de relaciones debe ser cuadrada");

    vector<GradoCategoria> grados;
    grados.reserve(n);
    for (int i=0; i<n; ++i) {
        GradoCategoria g = {i,0,0,0,0.0,0.0,0,0};
        for (int j=0; j<n; ++j) {
            if (i==j) continue;
            if (R[j][i]>0) ++g.entrada;
            if (R[i][j]>0) ++g.salida;
            if (R[i][j]>0 || R[j][i]>0) ++g.vecinos;
            // Misma intensidad simetrica que se utiliza en Prim.
            g.gradoPonderado += (R[i][j]+R[j][i])/2.0;
        }
        if (n>1) g.centralidad = (double)g.vecinos/(n-1);
        grados.push_back(g);
    }

    // Clasificacion independiente por grado ponderado (fuerza).
    vector<int> orden(n);
    iota(orden.begin(),orden.end(),0);
    sort(orden.begin(),orden.end(),[&grados](int a,int b) {
        if (grados[a].gradoPonderado != grados[b].gradoPonderado)
            return grados[a].gradoPonderado > grados[b].gradoPonderado;
        return a<b;
    });
    // Empates numericos con tolerancia relativa para evitar que el
    // redondeo de las sumas de double cree puestos distintos.
    int inicioGrupo=0;
    for (int k=0; k<n; ++k) {
        const int i=orden[k];
        double w=grados[i].gradoPonderado;
        double referencia=grados[orden[inicioGrupo]].gradoPonderado;
        if (fabs(w-referencia)>1e-12*max(fabs(w),fabs(referencia)))
            inicioGrupo=k;
        grados[i].puestoPonderado=inicioGrupo+1;
    }

    // Clasificacion principal: vecinos distintos; la fuerza desempata
    // solamente el orden de presentacion, no el puesto por grado.
    sort(grados.begin(),grados.end(),[](const GradoCategoria& a,const GradoCategoria& b) {
        if (a.vecinos!=b.vecinos) return a.vecinos>b.vecinos;
        if (a.gradoPonderado!=b.gradoPonderado) return a.gradoPonderado>b.gradoPonderado;
        return a.indice<b.indice;
    });
    for (int k=0; k<n; ++k) {
        if (k>0 && grados[k].vecinos==grados[k-1].vecinos)
            grados[k].puestoGrado=grados[k-1].puestoGrado;
        else grados[k].puestoGrado=k+1;
    }
    return grados;
}
