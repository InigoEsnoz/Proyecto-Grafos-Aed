# Proyecto Wikipedia — AED

Proyecto C++11 con cuatro módulos de investigación independientes, un TAD
Grafo común (listas de adyacencia) y un menú de ejecución.

## Archivos

- Grafo.h / Grafo.cpp: representación del grafo y carga de los tres CSV.
- NumeroMinimoClics.h / .cpp: BFS, distancias y reconstrucción mediante padres.
- ProximidadTematica.h / .cpp: BFS por origen, comparación de distancias
  y proporción de destinos alcanzables.
- RelacionesTematicas.h / .cpp: grafo dirigido ponderado de categorías
  y densidad de enlaces normalizada por tamaño y solapamiento.
- ConexionesPrincipales.h / .cpp: Prim, adaptado a relaciones de máxima
  intensidad y al caso de varias componentes (bosque).
- main.cpp: menú, selección de muestras y pruebas básicas.
- CMakeLists.txt: compilación alternativa mediante CMake.

## Compilación en VS Code (Windows con MinGW)
Abrir la carpeta del proyecto y ejecutar en la terminal:
```powershell
g++ -std=c++11 -O2 main.cpp Grafo.cpp NumeroMinimoClics.cpp ProximidadTematica.cpp RelacionesTematicas.cpp ConexionesPrincipales.cpp -o wikipedia.exe
.\wikipedia.exe --pruebas
.\wikipedia.exe
```

Antes de ejecutar el menú, colocar articulos.csv, enlaces.csv y categorias.csv
dentro de dataset_wikipedia, junto a main.cpp, o indicar la ruta:
```powershell
.\wikipedia.exe "C:\ruta\dataset_wikipedia"
```

Los títulos y nombres de categorías deben coincidir exactamente con los CSV
(UTF-8). En Windows, si hay problemas con tildes, usar una terminal UTF-8
(por ejemplo, ejecutar chcp 65001 antes del programa).
El dataset no está incluido. Se presupone que los enlaces del CSV son únicos,
como en el generador Python, y los IDs de artículos son consecutivos desde cero.
La opción de proximidad usa por defecto hasta 10 orígenes y 100 destinos por
grupo, con semilla inicial 42. Las categorías se comparan respecto a la pertenencia
a las dos seleccionadas, no a todas las categorías posibles.
El análisis de Prim usa 2–100 categorías seleccionadas y no conserva todas
las aristas: devuelve un árbol o bosque que maximiza la intensidad total.
