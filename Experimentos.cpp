// Automatizacion de los experimentos del proyecto AED. C++11.
#include "Grafo.h"
#include "NumeroMinimoClics.h"
#include "ProximidadTematica.h"
#include "RelacionesTematicas.h"
#include "ConexionesPrincipales.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <string>
#include <vector>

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

using Reloj = chrono::steady_clock;

double ms(Reloj::time_point inicio) {
    return chrono::duration<double, milli>(Reloj::now() - inicio).count();
}

string csv(const string& s) {
    string r = "\"";
    for (char c : s) { if (c == '"') r += '"'; r += c; }
    return r + "\"";
}

ofstream salida(const string& prefijo, const string& sufijo) {
    string ruta = prefijo + sufijo + ".csv";
    ofstream f(ruta);
    if (!f) throw runtime_error("No se puede escribir: " + ruta);
    f << setprecision(12);
    return f;
}

string listaIDs(const vector<int>& ids) {
    ostringstream s;
    for (size_t i=0;i<ids.size();++i) { if(i) s<<';'; s<<ids[i]; }
    return s.str();
}

struct Config {
    int origenesClics, destinosClics, paresCategorias, origenesProx, destinosProx, maxCategorias;
};

vector<int> seleccionarCategorias(const Dataset& d, const FiltroCategorias& filtro, int maximo, const string& archivo, mt19937& gen) {
    vector<int> ids;
    if (!archivo.empty()) {
        ifstream f(archivo);
        if (!f) throw runtime_error("No se puede abrir lista de categorias: " + archivo);
        set<int> vistos;
        string nombre;
        bool primera=true;
        while (getline(f,nombre)) {
            if (primera && nombre.compare(0,3,"\xEF\xBB\xBF")==0) nombre.erase(0,3);
            primera=false;
            if (!nombre.empty() && nombre.back()=='\r') nombre.pop_back();
            if (nombre.empty()) continue;
            auto it=d.idCategoria.find(nombre);
            if(it==d.idCategoria.end()) throw runtime_error("Categoria no encontrada: " + nombre);
            if(!filtro.motivoExclusion[it->second].empty()) {
                cerr<<"Categoria de la lista omitida: "<<nombre<<" ("<<filtro.motivoExclusion[it->second]<<")\n";
                continue;
            }
            if(vistos.insert(it->second).second) ids.push_back(it->second);
        }
        if(ids.size()<2) throw runtime_error("La lista debe tener al menos dos categorias tematicas distintas");
        if(ids.size()>(size_t)maximo) ids.resize(maximo);
    } else {
        // Seleccion aleatoria entre categorias suficientemente numerosas.
        for(int i=0;i<(int)d.categorias.size();++i)
            if(filtro.motivoExclusion[i].empty() && d.articulosCategoria[i].size()>=100) ids.push_back(i);
        // Fallback para datasets pequenos.
        if(ids.size()<2) {
            ids.clear();
            for(int i=0;i<(int)d.categorias.size();++i)
                if(filtro.motivoExclusion[i].empty() && d.articulosCategoria[i].size()>=2) ids.push_back(i);
        }
        shuffle(ids.begin(),ids.end(),gen);
        if(ids.size()>(size_t)maximo) ids.resize(maximo);
    }
    return ids;
}

void clics(const Dataset& d, const Config& cfg, mt19937& gen, const string& prefijo, ofstream& resumen) {
    auto f = salida(prefijo,"clics");
    auto tiempos = salida(prefijo,"tiempos_bfs");
    f<<"origen_id,origen,destino_id,destino,clics,alcanzable\n";
    tiempos<<"origen_id,origen,pares,tiempo_bfs_ms\n";
    vector<int> ids(d.G.size()); iota(ids.begin(),ids.end(),0);
    auto origenes=muestra(move(ids),cfg.origenesClics,gen);
    Estadisticas est;
    double tiempo=0;
    int maximo=-1;
    auto h=salida(prefijo,"histograma_clics");
    vector<long long> hist;
    for(int s:origenes) {
        set<int> destinos;
        int n=min(cfg.destinosClics,(int)d.G.size()-1);
        uniform_int_distribution<int> u(0,(int)d.G.size()-1);
        while((int)destinos.size()<n) {
            int v=u(gen); if(v!=s) destinos.insert(v);
        }
        auto t=Reloj::now();
        auto D=BFS_distancias(d.G,s);
        double dur=ms(t); tiempo+=dur;
        tiempos<<s<<','<<csv(d.articulos[s])<<','<<destinos.size()<<','<<dur<<'\n';
        for(int v:destinos) {
            est.agregar(D[v]);
            if(D[v]>=0) {
                if((size_t)D[v]>=hist.size()) hist.resize(D[v]+1,0);
                ++hist[D[v]]; maximo=max(maximo,D[v]);
            }
            f<<s<<','<<csv(d.articulos[s])<<','<<v<<','<<csv(d.articulos[v])<<','<<D[v]<<','<<(D[v]>=0)<<'\n';
        }
        cerr<<"BFS clics: "<<s<<" terminado\n";
    }
    h<<"clics,frecuencia\n";
    for(size_t i=0;i<hist.size();++i) if(hist[i]) h<<i<<','<<hist[i]<<'\n';
    h<<"-1,"<<est.noAlcanzables<<'\n';
    resumen<<"clics,pares,"<<est.alcanzables+est.noAlcanzables<<"\n";
    resumen<<"clics,alcanzables,"<<est.alcanzables<<"\n";
    resumen<<"clics,no_alcanzables,"<<est.noAlcanzables<<"\n";
    resumen<<"clics,media_alcanzables,"<<est.media()<<"\n";
    resumen<<"clics,porcentaje_alcanzable,"<<est.porcentajeAlcanzable()<<"\n";
    resumen<<"clics,maximo_observado,"<<maximo<<"\n";
    resumen<<"clics,tiempo_bfs_ms,"<<tiempo<<"\n";
}

void proximidad(const Dataset& d,const vector<int>& cat,const Config& cfg,mt19937& gen,const string& prefijo,ofstream& resumen) {
    auto f=salida(prefijo,"proximidad");
    f<<"categoria_A,categoria_B,origenes,destinos_por_grupo,pares_misma,alcanzables_misma,no_alcanzables_misma,media_misma,pct_misma,pares_otra,alcanzables_otra,no_alcanzables_otra,media_otra,pct_otra,tiempo_ms\n";
    auto m=salida(prefijo,"muestras_proximidad");
    m<<"categoria_A,categoria_B,origenes_id,destinos_A_id,destinos_B_id\n";
    vector<pair<int,int>> pares;
    for(int a:cat) for(int b:cat) if(a!=b) pares.push_back(make_pair(a,b));
    shuffle(pares.begin(),pares.end(),gen);
    int realizados=0;
    for(const auto& par:pares) {
        if(realizados>=cfg.paresCategorias) break;
        int a=par.first,b=par.second;
        vector<int>A,B;
        const auto& X=d.articulosCategoria[a];
        const auto& Y=d.articulosCategoria[b];
        set_difference(X.begin(),X.end(),Y.begin(),Y.end(),back_inserter(A));
        set_difference(Y.begin(),Y.end(),X.begin(),X.end(),back_inserter(B));
        if(A.size()<2 || B.empty()) continue;
        auto origenes=muestra(A,min((size_t)cfg.origenesProx,A.size()-1),gen);
        sort(origenes.begin(),origenes.end());
        vector<int> restantes;
        set_difference(A.begin(),A.end(),origenes.begin(),origenes.end(),back_inserter(restantes));
        size_t k=min({(size_t)cfg.destinosProx,restantes.size(),B.size()});
        auto DA=muestra(move(restantes),k,gen);
        auto DB=muestra(move(B),k,gen);
        Estadisticas misma,otra;
        auto t=Reloj::now();
        estudiarProximidad(d.G,origenes,DA,DB,misma,otra);
        double dur=ms(t);
        const string x=csv(d.categorias[a]), y=csv(d.categorias[b]);
        f<<x<<','<<y<<','<<origenes.size()<<','<<k<<','<<misma.alcanzables+misma.noAlcanzables<<','<<misma.alcanzables<<','<<misma.noAlcanzables<<','<<misma.media()<<','<<misma.porcentajeAlcanzable()<<','<<otra.alcanzables+otra.noAlcanzables<<','<<otra.alcanzables<<','<<otra.noAlcanzables<<','<<otra.media()<<','<<otra.porcentajeAlcanzable()<<','<<dur<<'\n';
        m<<x<<','<<y<<','<<csv(listaIDs(origenes))<<','<<csv(listaIDs(DA))<<','<<csv(listaIDs(DB))<<'\n';
        f.flush(); m.flush();
        cerr<<"Proximidad: "<<++realizados<<"/"<<cfg.paresCategorias<<"\n";
    }
    resumen<<"proximidad,pares_categorias_realizados,"<<realizados<<"\n";
    if(realizados<cfg.paresCategorias) cerr<<"Aviso: no hay suficientes pares validos de categorias.\n";
}

void relaciones(const Dataset& d,const vector<int>& cat,const string& prefijo,ofstream& resumen) {
    auto f=salida(prefijo,"relaciones");
    auto p=salida(prefijo,"prim");
    auto stats=salida(prefijo,"prim_resumen");
    auto cats=salida(prefijo,"categorias");
    auto central=salida(prefijo,"centralidad");
    f<<"origen,destino,enlaces,densidad\n";
    p<<"n_categorias,categoria,padre,intensidad\n";
    stats<<"n_categorias,componentes,aristas,intensidad_total,tiempo_prim_ms\n";
    cats<<"orden,id_categoria,categoria,articulos\n";
    central<<"puesto_grado,puesto_ponderado,id_categoria,categoria,articulos,n_categorias,grado_entrada,grado_salida,vecinos_distintos,centralidad_grado,grado_ponderado\n";
    const int n=(int)cat.size();
    if(n==0) { resumen<<"relaciones,categorias,0\n"; return; }
    vector<vector<int>> cs(d.G.size());
    for(int j=0;j<n;++j) {
        const auto& miembros=d.articulosCategoria[cat[j]];
        cats<<j<<','<<cat[j]<<','<<csv(d.categorias[cat[j]])<<','<<miembros.size()<<'\n';
        for(int v:miembros) cs[v].push_back(j);
    }
    auto t=Reloj::now();
    auto C=construirGrafoCategorias(d.G,cs,n);
    double tc=ms(t); t=Reloj::now();
    auto R=normalizarGrafo(C,cs);
    double tr=ms(t);
    resumen<<"relaciones,categorias,"<<n<<"\n";
    resumen<<"relaciones,tiempo_construccion_ms,"<<tc<<"\n";
    resumen<<"relaciones,tiempo_normalizacion_ms,"<<tr<<"\n";
    for(int i=0;i<n;++i) for(int j=0;j<n;++j) if(i!=j)
        f<<csv(d.categorias[cat[i]])<<','<<csv(d.categorias[cat[j]])<<','<<C[i][j]<<','<<R[i][j]<<'\n';
    // Centralidad sobre todas las categorias seleccionadas en este experimento.
    t=Reloj::now();
    auto grados=calcularGrados(R);
    double tg=ms(t);
    int maxVecinos=0, lideresGrado=0;
    double maxPonderado=0;
    for(const auto& g:grados) {
        int id=cat[g.indice];
        central<<g.puestoGrado<<','<<g.puestoPonderado<<','<<id<<','
               <<csv(d.categorias[id])<<','<<d.articulosCategoria[id].size()<<','
               <<n<<','<<g.entrada<<','<<g.salida<<','<<g.vecinos<<','
               <<g.centralidad<<','<<g.gradoPonderado<<'\n';
        maxVecinos=max(maxVecinos,g.vecinos);
        maxPonderado=max(maxPonderado,g.gradoPonderado);
        if(g.puestoGrado==1) ++lideresGrado;
    }
    resumen<<"centralidad,categorias,"<<n<<"\n";
    resumen<<"centralidad,max_vecinos,"<<maxVecinos<<"\n";
    resumen<<"centralidad,categorias_puesto_grado_1,"<<lideresGrado<<"\n";
    resumen<<"centralidad,max_grado_ponderado,"<<maxPonderado<<"\n";
    resumen<<"centralidad,tiempo_ms,"<<tg<<"\n";
    // Subgrafos anidados: no se reconstruye el grafo de articulos.
    set<int> tamanos;
    for(int k:{5,10,20,50}) if(k<=n) tamanos.insert(k);
    if(n>0) tamanos.insert(n);
    for(int k:tamanos) {
        Matriz S(k,vector<double>(k,0));
        for(int i=0;i<k;++i) for(int j=0;j<k;++j) S[i][j]=R[i][j];
        t=Reloj::now(); auto P=Prim(S); double tp=ms(t);
        int componentes=0; double intensidad=0;
        for(int i=0;i<k;++i) {
            p<<k<<','<<csv(d.categorias[cat[i]])<<',';
            if(P[i]<0) { ++componentes; p<<"\"\",0\n"; }
            else {
                double w=(S[i][P[i]]+S[P[i]][i])/2;
                intensidad+=w;
                p<<csv(d.categorias[cat[P[i]]])<<','<<w<<'\n';
            }
        }
        stats<<k<<','<<componentes<<','<<k-componentes<<','<<intensidad<<','<<tp<<'\n';
    }
}

int main(int argc,char** argv) {
    try {
        string carpeta=argc>1?argv[1]:"dataset_wikipedia";
        string modo=argc>2?argv[2]:"rapido";
        if(modo!="rapido" && modo!="completo") throw runtime_error("Modo: rapido o completo");
        unsigned semilla=argc>3?static_cast<unsigned>(stoul(argv[3])):42;
        string lista=argc>4?argv[4]:"";
        if(argc>5) throw runtime_error("Uso: experimentos.exe [dataset] [rapido|completo] [semilla] [categorias.txt]");
        Config cfg=modo=="rapido"?Config{5,4,3,3,20,10}:Config{10,10,10,10,100,50};
        string prefijo="resultados_filtrados_"+modo+"_"+to_string(semilla)+"_";
        cerr<<"Cargando dataset...\n";
        auto t=Reloj::now(); auto d=cargarDataset(carpeta); const FiltroCategorias filtro(d,carpeta); double carga=ms(t);
        mt19937 gen(semilla);
        if(!filtro.filtroOcultas)
            cerr<<"Aviso: no hay categorias_ocultas.txt; filtro por nombre y lista manual (si existe).\n";
        auto excl=salida(prefijo,"categorias_excluidas");
        excl<<"id_categoria,categoria,articulos,motivo\n";
        size_t excluidas=0;
        for(size_t i=0;i<d.categorias.size();++i) if(!filtro.motivoExclusion[i].empty()) {
            excl<<i<<','<<csv(d.categorias[i])<<','<<d.articulosCategoria[i].size()<<','
                <<csv(filtro.motivoExclusion[i])<<'\n';
            ++excluidas;
        }
        excl.close();
        cerr<<"Categorias excluidas: "<<excluidas<<"; elegibles: "<<d.categorias.size()-excluidas<<'\n';
        auto cat=seleccionarCategorias(d,filtro,cfg.maxCategorias,lista,gen);
        if(cat.size()<2) throw runtime_error("No hay al menos dos categorias tematicas elegibles");
        auto r=salida(prefijo,"resumen");
        r<<"estudio,metrica,valor\n";
        r<<"dataset,ruta,"<<csv(carpeta)<<"\n"
         <<"dataset,articulos,"<<d.G.size()<<"\n"
         <<"dataset,enlaces,"<<d.G.numAristas()<<"\n"
         <<"dataset,categorias_total,"<<d.categorias.size()<<"\n"
         <<"dataset,categorias_excluidas,"<<excluidas<<"\n"
         <<"dataset,categorias_elegibles,"<<d.categorias.size()-excluidas<<"\n"
         <<"config,filtro_ocultas_disponible,"<<filtro.filtroOcultas<<"\n"
         <<"config,filtro_manual_disponible,"<<filtro.filtroManual<<"\n"
         <<"config,filtro,reglas_nombre_v1\n"
         <<"dataset,carga_ms,"<<carga<<"\n"
         <<"config,modo,"<<modo<<"\nconfig,semilla,"<<semilla<<"\n"
         <<"config,lista,"<<csv(lista)<<"\n";
        cerr<<"Experimento 1/4: caminos minimos\n";
        clics(d,cfg,gen,prefijo,r);
        cerr<<"Experimento 2/4: proximidad tematica\n";
        proximidad(d,cat,cfg,gen,prefijo,r);
        cerr<<"Experimentos 3 y 4: relaciones, centralidad y Prim\n";
        relaciones(d,cat,prefijo,r);
        cout<<"Finalizado. CSV generados con prefijo "<<prefijo<<'\n';
    } catch(const exception& e) { cerr<<"Error: "<<e.what()<<'\n'; return 1; }
}
