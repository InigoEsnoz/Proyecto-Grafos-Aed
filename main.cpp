#include "Grafo.h"
#include "NumeroMinimoClics.h"
#include "ProximidadTematica.h"
#include "RelacionesTematicas.h"
#include "ConexionesPrincipales.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <utility>
using namespace std;

// Filtro local: mantenido dentro de este ejecutable para no modificar Grafo.
namespace filtro_local {
// Reglas conservadoras sobre el nombre; no equivalen a una etiqueta oficial.
static string normalizarNombre(string s) {
    const pair<string,string> equivalencias[] = {
        {u8"Á","a"},{u8"É","e"},{u8"Í","i"},{u8"Ó","o"},{u8"Ú","u"},
        {u8"á","a"},{u8"é","e"},{u8"í","i"},{u8"ó","o"},{u8"ú","u"},
        {u8"Ü","u"},{u8"ü","u"}
    };
    for (const auto& p:equivalencias) {
        size_t pos=0;
        while ((pos=s.find(p.first,pos))!=string::npos) {
            s.replace(pos,p.first.size(),p.second);
            pos+=p.second.size();
        }
    }
    for (char& c:s) {
        if (c>='A' && c<='Z') c=char(c-'A'+'a');
        else if (c=='_') c=' ';
    }
    return s;
}

string motivoCategoriaAdministrativa(const string& nombre) {
    const string s=normalizarNombre(nombre);
    const char* prefijos[]={
        "wikipedia:", "wikiproyecto:", "wikiproyectos:",
        "articulos de wikipedia ", "articulos con ", "articulos sin ",
        "articulos que necesitan ", "articulos que requieren ",
        "articulos buenos en ", "articulos destacados en ",
        "paginas de wikipedia ", "paginas con ", "paginas sin ",
        "paginas que utilizan ", "paginas que usan ", "paginas que requieren ",
        "categorias ocultas", "categorias de mantenimiento",
        "mantenimiento de wikipedia", "control de autoridades",
        "wikipedia articles ", "all articles ", "articles with ",
        "articles needing ", "articles lacking ", "articles containing ",
        "articles using ", "pages with ", "pages using ",
        "hidden categories", "tracking categories", "maintenance categories"
    };
    for (const char* regla:prefijos)
        if (s.compare(0,string(regla).size(),regla)==0)
            return string("regla_nombre: ")+regla;
    return "";
}

static unordered_set<string> leerExclusiones(const string& ruta, bool& presente) {
    ifstream f(ruta);
    presente=bool(f);
    unordered_set<string> nombres;
    if (!presente) return nombres;
    string s;
    bool primera=true;
    while(getline(f,s)) {
        if(primera && s.compare(0,3,"\xEF\xBB\xBF")==0) s.erase(0,3);
        primera=false;
        if(!s.empty() && s.back()=='\r') s.pop_back();
        if(!s.empty()) nombres.insert(s);
    }
    if(f.bad()) throw runtime_error("Error al leer: "+ruta);
    return nombres;
}

struct FiltroCategorias {
    vector<string> motivoExclusion;
    bool filtroOcultas=false, filtroManual=false;

    FiltroCategorias(const Dataset& d, const string& carpeta) {
        auto ocultas=leerExclusiones(carpeta+"/categorias_ocultas.txt",filtroOcultas);
        auto manuales=leerExclusiones(carpeta+"/categorias_excluidas.txt",filtroManual);
        motivoExclusion.resize(d.categorias.size());
        for(size_t i=0;i<d.categorias.size();++i) {
            const string& nombre=d.categorias[i];
            if(manuales.count(nombre)) motivoExclusion[i]="lista_manual";
            else if(ocultas.count(nombre)) motivoExclusion[i]="categoria_oculta";
            else motivoExclusion[i]=motivoCategoriaAdministrativa(nombre);
        }
    }

    int idTematica(const Dataset& d, const string& nombre) const {
        auto it=d.idCategoria.find(nombre);
        if(it==d.idCategoria.end()) throw runtime_error("Categoria no encontrada: "+nombre);
        int id=it->second;
        if(!motivoExclusion.at(id).empty())
            throw runtime_error("Categoria excluida: "+nombre+" ("+motivoExclusion[id]+")");
        return id;
    }
};
}
using filtro_local::FiltroCategorias;


string pedir(const string& mensaje) {
    cout << mensaje;
    string s;
    if (!getline(cin,s)) throw runtime_error("Fin de entrada");
    return s;
}

void camino(const Dataset& d) {
    int s = d.idArticulo.at(pedir("Articulo origen (titulo exacto): "));
    int t = d.idArticulo.at(pedir("Articulo destino (titulo exacto): "));
    vector<int> P;
    int clics = BFS(d.G,s,t,P);
    if (clics < 0) cout << "No existe camino.\n";
    else {
        cout << "Clics: " << clics << '\n';
        for (int v : recuperarCamino(P,t)) cout << d.articulos[v] << '\n';
    }
}

void proximidad(const Dataset& d, const FiltroCategorias& filtro, mt19937& gen) {
    int a = filtro.idTematica(d,pedir("Categoria A (nombre exacto): "));
    int b = filtro.idTematica(d,pedir("Categoria B (nombre exacto): "));
    if (a == b) throw runtime_error("Seleccione categorias diferentes");
    // Grupos exclusivos respecto de estas dos categorias.
    vector<int> A,B;
    const auto& X = d.articulosCategoria[a];
    const auto& Y = d.articulosCategoria[b];
    set_difference(X.begin(),X.end(),Y.begin(),Y.end(),back_inserter(A));
    set_difference(Y.begin(),Y.end(),X.begin(),X.end(),back_inserter(B));
    if (A.size()<2 || B.empty()) throw runtime_error("Muestra insuficiente");
    auto origenes = muestra(A,min<size_t>(10,A.size()-1),gen);
    sort(origenes.begin(),origenes.end());
    vector<int> destinos;
    set_difference(A.begin(),A.end(),origenes.begin(),origenes.end(),back_inserter(destinos));
    size_t m = min({size_t(100),destinos.size(),B.size()});
    auto destinosA = muestra(destinos,m,gen);
    auto destinosB = muestra(B,m,gen);
    Estadisticas misma,diferente;
    estudiarProximidad(d.G,origenes,destinosA,destinosB,misma,diferente);
    cout << "Origenes: " << origenes.size() << "; destinos por grupo: " << m << '\n';
    mostrarEstadisticas("Misma categoria",misma);
    mostrarEstadisticas("Otra categoria",diferente);
}

vector<int> seleccionarCategorias(const Dataset& d, const FiltroCategorias& filtro) {
    int n = stoi(pedir("Numero de categorias (2-100): "));
    if (n<2 || n>100) throw runtime_error("Seleccione entre 2 y 100");
    vector<int> ids;
    for (int i=0;i<n;++i) {
        int c = filtro.idTematica(d,pedir("Categoria "+to_string(i+1)+": "));
        if (find(ids.begin(),ids.end(),c)!=ids.end())
            throw runtime_error("Categoria repetida");
        ids.push_back(c);
    }
    return ids;
}

enum class EstudioCategorias { Relaciones, Prim, Centralidad };

void mostrarGrados(const Dataset& d, const vector<int>& seleccion,
                   const vector<GradoCategoria>& grados) {
    cout << "\nCentralidad dentro de las " << seleccion.size()
         << " categorias seleccionadas:\n";
    cout << "Orden por vecinos distintos (los empates conservan el mismo puesto).\n";
    cout << "Puesto | Categoria | Entrada | Salida | Vecinos | Centralidad"
         << " | Grado ponderado | Puesto ponderado\n";
    const auto precisionAnterior = cout.precision();
    cout << setprecision(10);
    for (const auto& g : grados)
        cout << g.puestoGrado << " | " << d.categorias[seleccion[g.indice]]
             << " | " << g.entrada << " | " << g.salida
             << " | " << g.vecinos << " | " << g.centralidad
             << " | " << g.gradoPonderado << " | " << g.puestoPonderado << '\n';
    cout.precision(precisionAnterior);
    cout << "Puesto ponderado: 1 indica la mayor suma de intensidades.\n";
}

void relaciones(const Dataset& d, const FiltroCategorias& filtro, EstudioCategorias estudio) {
    auto seleccion = seleccionarCategorias(d,filtro);
    int n = (int)seleccion.size();
    vector<vector<int>> cs(d.G.size());
    for (int i=0;i<n;++i)
        for (int v : d.articulosCategoria[seleccion[i]]) cs[v].push_back(i);

    auto C = construirGrafoCategorias(d.G,cs,n);
    auto R = normalizarGrafo(C,cs);

    if (estudio == EstudioCategorias::Relaciones) {
        cout << "Relaciones dirigidas (enlaces, densidad):\n";
        for (int i=0;i<n;++i) for (int j=0;j<n;++j)
            if (i!=j) cout << d.categorias[seleccion[i]] << " -> "
                << d.categorias[seleccion[j]] << ": " << C[i][j]
                << ", " << R[i][j] << '\n';
        mostrarGrados(d,seleccion,calcularGrados(R));
    } else if (estudio == EstudioCategorias::Prim) {
        auto P = Prim(R);
        cout << "Bosque de expansion de intensidad maxima:\n";
        for (int i=0;i<n;++i) {
            if (P[i]>=0)
                cout << d.categorias[seleccion[i]] << " -- "
                    << d.categorias[seleccion[P[i]]] << ": "
                    << (R[i][P[i]]+R[P[i]][i])/2 << '\n';
            else cout << "Raiz de componente: " << d.categorias[seleccion[i]] << '\n';
        }
    } else {
        mostrarGrados(d,seleccion,calcularGrados(R));
    }
}

void pruebas() {
    Grafo G(6);
    for (auto e : vector<pair<int,int>>{{0,1},{0,2},{1,3},{2,3},{2,4},{3,5},{4,5}})
        G.insertarArista(e.first,e.second);
    assert(G.size()==6 && G.numAristas()==7);
    vector<int> P;
    assert(BFS(G,0,5,P)==3);
    assert((recuperarCamino(P,5)==vector<int>{0,1,3,5}));
    assert(BFS(G,5,0,P)==-1 && recuperarCamino(P,0).empty());
    assert(BFS(G,0,0,P)==0);
    Estadisticas A,B;
    estudiarProximidad(G,{0},{1,2},{5},A,B);
    assert(A.media()==1 && B.media()==3);
    Grafo H(5);
    for (auto e : vector<pair<int,int>>{{0,1},{1,0},{1,2},{2,3},{3,2}})
        H.insertarArista(e.first,e.second);
    vector<vector<int>> cs={{0},{0},{1},{1},{2}};
    auto C=construirGrafoCategorias(H,cs,3);
    auto R=normalizarGrafo(C,cs);
    assert(C[0][1]==1 && R[0][1]==0.25);
    assert((Prim(R)==vector<int>{-1,0,-1}));
    // Grafo dirigido con conexiones reciprocas, un vecino aislado y bucles.
    Matriz M={{1.,0.4,0.,0.},{0.2,0.,0.6,0.},{0.,0.,0.,0.},{0.,0.,0.,0.}};
    auto grados=calcularGrados(M);
    assert(grados.size()==4);
    assert(grados[0].indice==1 && grados[0].entrada==1 && grados[0].salida==2);
    assert(grados[0].vecinos==2 && abs(grados[0].centralidad-2./3)<1e-12);
    assert(abs(grados[0].gradoPonderado-0.6)<1e-12);
    assert(grados[0].puestoGrado==1 && grados[0].puestoPonderado==1);
    assert(grados[1].vecinos==1 && grados[2].vecinos==1);
    assert(grados[1].puestoGrado==2 && grados[2].puestoGrado==2);
    assert(grados[3].indice==3 && grados[3].vecinos==0 && grados[3].centralidad==0);
    auto unica=calcularGrados(Matriz{{1.0}});
    assert(unica[0].vecinos==0 && unica[0].centralidad==0 && unica[0].gradoPonderado==0);
    assert(calcularGrados(Matriz{}).empty());
    assert(!filtro_local::motivoCategoriaAdministrativa(u8"Wikipedia:Artículos buenos en la Wikipedia en sueco").empty());
    assert(!filtro_local::motivoCategoriaAdministrativa(u8"ARTÍCULOS_CON_REFERENCIAS").empty());
    assert(filtro_local::motivoCategoriaAdministrativa(u8"Matemáticas").empty());
    assert(filtro_local::motivoCategoriaAdministrativa("Historia de Wikipedia").empty());
    auto campos=leerCSV("0,\"Articulo, \"\"nombre\"\"\",9");
    assert(campos.size()==3 && campos[1]=="Articulo, \"nombre\"");
    cout << "Pruebas superadas.\n";
}

int main(int argc,char** argv) {
    try {
        if (argc>1 && string(argv[1])=="--pruebas") {
            pruebas(); return 0;
        }
        cout << "Cargando dataset...\n";
        string carpeta=argc>1?argv[1]:"dataset_wikipedia";
        auto d=cargarDataset(carpeta);
        const FiltroCategorias filtro(d,carpeta);
        cout << "Articulos: " << d.G.size() << "; enlaces: " << d.G.numAristas()
            << "; categorias: " << d.categorias.size() << '\n';
        size_t excluidas=0;
        for(const auto& motivo:filtro.motivoExclusion) if(!motivo.empty()) ++excluidas;
        cout << "Categorias excluidas: " << excluidas << "; elegibles: "
             << d.categorias.size()-excluidas << '\n';
        if(!filtro.filtroOcultas)
            cout << "Aviso: no hay categorias_ocultas.txt; filtro por nombre y lista manual (si existe).\n";
        mt19937 gen(42);
        while (true) {
            cout << "\n1. Numero minimo de clics\n2. Proximidad tematica\n"
                << "3. Relaciones tematicas\n4. Conexiones principales (Prim)\n5. Centralidad de categorias\n0. Salir\n";
            string op;
            if (!getline(cin,op) || op=="0") break;
            try {
                if (op=="1") camino(d);
                else if (op=="2") proximidad(d,filtro,gen);
                else if (op=="3") relaciones(d,filtro,EstudioCategorias::Relaciones);
                else if (op=="4") relaciones(d,filtro,EstudioCategorias::Prim);
                else if (op=="5") relaciones(d,filtro,EstudioCategorias::Centralidad);
                else cout << "Opcion desconocida.\n";
            } catch (const exception& e) { cerr << "Error: " << e.what() << '\n'; }
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n'; return 1;
    }
}
