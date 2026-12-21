# Proyecto Wikipedia — AED

Proyecto de investigación de **Algoritmos y Estructuras de Datos (AED)** desarrollado en C++11. Estudia la estructura de enlaces de Wikipedia mediante la representación de sus artículos y categorías como grafos, aplicando algoritmos de búsqueda, análisis de conectividad y expansión de intensidad máxima.

El proyecto ofrece dos programas: un menú interactivo para realizar consultas y un ejecutable que automatiza los experimentos y almacena sus resultados en archivos CSV.

## Objetivos

- Calcular el número mínimo de clics necesarios para navegar entre dos artículos.
- Comprobar si los artículos de una misma categoría están, en promedio, más próximos entre sí que los de categorías diferentes.
- Identificar las relaciones temáticas entre categorías y cuantificar su intensidad.
- Determinar las categorías con mayor centralidad de grado y grado ponderado.
- Identificar las conexiones principales mediante un árbol o bosque de expansión de máxima intensidad.

## Estructura del repositorio

| Archivo | Descripción |
| --- | --- |
| [Grafo.h](Grafo.h) | Declaración del TAD grafo, estructuras del dataset e interfaces de lectura. |
| [Grafo.cpp](Grafo.cpp) | Implementación del grafo dirigido mediante listas de adyacencia y carga de los tres CSV. |
| [NumeroMinimoClics.h](NumeroMinimoClics.h) | Declaración de BFS, cálculo de distancias y reconstrucción de caminos. |
| [NumeroMinimoClics.cpp](NumeroMinimoClics.cpp) | Implementación del recorrido en anchura y del camino mínimo entre artículos. |
| [ProximidadTematica.h](ProximidadTematica.h) | Estructura de estadísticas e interfaces del estudio de proximidad. |
| [ProximidadTematica.cpp](ProximidadTematica.cpp) | Comparación de distancias y alcanzabilidad mediante BFS y selección de muestras. |
| [RelacionesTematicas.h](RelacionesTematicas.h) | Tipos de matrices, estructura de centralidad y declaraciones del análisis de categorías. |
| [RelacionesTematicas.cpp](RelacionesTematicas.cpp) | Construcción del grafo de categorías, normalización, grados de entrada y salida, centralidad y clasificación ponderada. |
| [ConexionesPrincipales.h](ConexionesPrincipales.h) | Declaración del algoritmo de Prim adaptado a la intensidad de las relaciones. |
| [ConexionesPrincipales.cpp](ConexionesPrincipales.cpp) | Obtención del árbol o bosque de expansión de máxima intensidad. |
| [main.cpp](main.cpp) | Menú interactivo, filtro de categorías administrativas y pruebas internas de los algoritmos. |
| [Experimentos.cpp](Experimentos.cpp) | Automatización de experimentos, selección de muestras, medición de tiempos y exportación de resultados. |
| [CMakeLists.txt](CMakeLists.txt) | Configuración alternativa de compilación con CMake y definición de una prueba automatizada. |
| [compilar_experimentos.bat](compilar_experimentos.bat) | Script de compilación del ejecutable de experimentos en Windows. |
| experimentos.exe | Ejecutable de Windows incluido en el ZIP original. Se recomienda recompilarlo a partir del código fuente actualizado. |
| [EXPERIMENTOS.txt](EXPERIMENTOS.txt) | Guía complementaria sobre la automatización y los archivos de resultados. |
| [Guia_titulos_Wikipedia.txt](Guia_titulos_Wikipedia.txt) | Ejemplos y procedimientos de búsqueda de títulos de artículos. |
| [Guia_enlaces_Wikipedia.txt](Guia_enlaces_Wikipedia.txt) | Descripción del CSV de enlaces y consultas para localizar enlaces entre artículos. |
| [Guia_categorias_Wikipedia.txt](Guia_categorias_Wikipedia.txt) | Descripción del CSV de categorías y consultas para localizar nombres exactos. |
| README.md | Documentación principal del repositorio. |

## Dataset

## Creación del dataset

El archivo `wikipedia_dataset.py` permite generar automáticamente el conjunto de datos necesario para ejecutar los algoritmos del proyecto, utilizando los volcados SQL oficiales de Wikimedia.

A diferencia de un rastreador web tradicional, el programa no necesita consultar individualmente cada página de Wikipedia, sino que procesa los archivos que contienen la información de sus artículos, hipervínculos y categorías.

### Requisitos

- Python 3.
- Conexión a Internet para descargar los volcados oficiales.
- Espacio de almacenamiento y memoria RAM suficientes para procesar el dataset.

No es necesario instalar bibliotecas externas de Python, ya que el programa utiliza exclusivamente módulos de la biblioteca estándar.

### Ejecución

Para generar el dataset de Wikipedia en español, ejecutar el siguiente comando desde la terminal de Visual Studio Code:

```powershell
python wikipedia_dataset.py --idioma es --salida dataset_wikipedia
```

También es posible generar el dataset correspondiente a Wikipedia en otros idiomas. Por ejemplo, para Wikipedia en inglés:

```powershell
python wikipedia_dataset.py --idioma en --salida dataset_wikipedia_en
```

### Parámetros disponibles

| Parámetro | Descripción | Valor por defecto |
|-----------|-------------|-------------------|
| `--idioma` | Idioma de Wikipedia que se desea procesar. | `es` |
| `--fecha` | Fecha del volcado en formato `YYYYMMDD` o `latest`. | `latest` |
| `--salida` | Directorio donde se almacenará el dataset. | `dataset_wikipedia` |
| `--solo-local` | Procesa los volcados previamente descargados sin volver a descargarlos. | Desactivado |

Para reproducir un experimento, se recomienda especificar la fecha de un volcado disponible en lugar de utilizar `latest`.

Si los volcados ya se encuentran descargados en la carpeta correspondiente, se puede ejecutar:

```powershell
python wikipedia_dataset.py --idioma es --salida dataset_wikipedia --solo-local
```

### Fuente de los datos

Los archivos se obtienen del repositorio oficial de volcados de Wikimedia:

https://dumps.wikimedia.org/

El programa utiliza las siguientes tablas:

| Tabla | Información |
|-------|-------------|
| `page` | Artículos, identificadores, títulos y redirecciones. |
| `redirect` | Destinos de las páginas de redirección. |
| `linktarget` | Destinos de los hipervínculos y las categorías. |
| `pagelinks` | Hipervínculos entre páginas. |
| `categorylinks` | Pertenencia de los artículos a las categorías. |

### Proceso de generación

El programa divide la construcción del dataset en cinco etapas:

1. **Artículos y redirecciones:** identifica los artículos del espacio de nombres principal de Wikipedia y les asigna identificadores consecutivos.
2. **Destinos de enlaces:** identifica los destinos válidos de los hipervínculos y resuelve las redirecciones.
3. **Hipervínculos:** construye las aristas dirigidas del grafo, eliminando los enlaces duplicados y los bucles mediante una base de datos temporal SQLite.
4. **Categorías:** obtiene las relaciones de pertenencia directa entre artículos y categorías.
5. **Estadísticas:** registra las características del dataset generado y los archivos utilizados como fuente.

### Archivos generados

Una vez finalizada la ejecución, se obtiene la siguiente estructura:

```text
dataset_wikipedia/
├── articulos.csv
├── enlaces.csv
├── categorias.csv
├── estadisticas.json
└── volcados/
    ├── eswiki-latest-page.sql.gz
    ├── eswiki-latest-redirect.sql.gz
    ├── eswiki-latest-linktarget.sql.gz
    ├── eswiki-latest-pagelinks.sql.gz
    └── eswiki-latest-categorylinks.sql.gz
```

| Archivo | Descripción |
|---------|-------------|
| `articulos.csv` | Identificadores internos, títulos e identificadores originales de Wikipedia. |
| `enlaces.csv` | Hipervínculos dirigidos entre los artículos. |
| `categorias.csv` | Relaciones de pertenencia entre artículos y categorías. |
| `estadisticas.json` | Número de artículos, enlaces, pertenencias a categorías e información sobre los volcados utilizados. |
| `volcados/` | Archivos SQL comprimidos descargados de Wikimedia. |

Únicamente los tres archivos CSV son necesarios para ejecutar los algoritmos implementados en C++.


~~~text
dataset_wikipedia/
├── articulos.csv
├── enlaces.csv
└── categorias.csv
~~~

| Archivo | Cabecera CSV | Contenido |
| --- | --- | --- |
| articulos.csv | id,titulo,page_id | Identificador interno, título exacto e identificador original de Wikipedia. |
| enlaces.csv | origen,destino | Hipervínculos dirigidos entre artículos. |
| categorias.csv | id_articulo,categoria | Pertenencia de los artículos a las categorías temáticas. |

Los identificadores internos de los artículos deben ser enteros consecutivos, comenzando en cero. Los enlaces y las pertenencias deben referirse al campo **id**, no al campo page_id. Los archivos deben estar codificados en UTF-8 y los pares de enlaces deben ser únicos. Un artículo puede pertenecer a varias categorías.

El programa carga los datos en memoria; no consulta Wikipedia directamente ni requiere conexión a Internet una vez generado el dataset.

Si se dispone del generador Python utilizado en el proyecto, puede ejecutarse por separado:

~~~powershell
python wikipedia_dataset.py --idioma es --salida dataset_wikipedia
~~~

### Filtrado de categorías

El programa interactivo y el de experimentos aplican reglas sobre los nombres de las categorías para excluir categorías administrativas, de mantenimiento y otras etiquetas auxiliares. Opcionalmente, se pueden colocar en la carpeta del dataset:

- **categorias_ocultas.txt:** nombres exactos de las categorías ocultas que se desea excluir.
- **categorias_excluidas.txt:** lista manual de categorías que se desea excluir.

Ambos archivos contienen una categoría por línea, sin cabecera. El filtro por nombre es heurístico: no garantiza identificar todas las categorías administrativas. Los identificadores y nombres de las guías corresponden al conjunto de datos para el que se elaboraron; conviene comprobarlos si se utiliza otro volcado de Wikipedia.

## Algoritmos implementados

### 1. Número mínimo de clics

Wikipedia se representa como un grafo dirigido no ponderado, donde los vértices son artículos y las aristas representan hipervínculos. Se utiliza **BFS (Breadth-First Search)** para obtener la distancia mínima desde el artículo de origen hasta el de destino y reconstruir el camino mediante un vector de padres.

Si no existe un camino dirigido entre ambos artículos, la distancia es -1.

### 2. Proximidad temática

Se seleccionan dos categorías y se forman grupos exclusivos respecto de ambas, evitando que un artículo perteneciente a las dos se utilice en uno de los grupos de comparación. A continuación, se seleccionan artículos de origen y destino, y se aplica BFS para calcular las distancias.

Se comparan la distancia media entre parejas alcanzables y el porcentaje de alcanzabilidad dentro de la misma categoría y entre categorías diferentes. La media excluye los destinos no alcanzables.

### 3. Relaciones temáticas

Se construye un grafo de categorías dirigido y ponderado, donde cada arista acumula los hipervínculos de los artículos pertenecientes a una categoría hacia los de otra categoría.

La intensidad dirigida se calcula normalizando el número de enlaces por el número de pares de artículos posibles:

**R(i,j) = L(i,j) / (N(i) · N(j) − S(i,j))**

Donde:

- L(i,j): número de hipervínculos de la categoría i a la categoría j.
- N(i), N(j): número de artículos de las categorías respectivas.
- S(i,j): número de artículos compartidos por ambas categorías.

Los bucles entre una categoría y ella misma no se incluyen en el grafo de categorías.

### 4. Conexiones principales

Se utiliza **Prim** sobre las relaciones simetrizadas, con intensidad:

**W(i,j) = (R(i,j) + R(j,i)) / 2**

Se priorizan las mayores intensidades mediante el coste 1 − W(i,j). El algoritmo obtiene un árbol de expansión de máxima intensidad total o un bosque cuando existen varias componentes conexas. No conserva todas las conexiones originales.

### 5. Centralidad de categorías

El programa calcula, para cada categoría:

- **Grado de entrada:** número de categorías distintas desde las que recibe enlaces.
- **Grado de salida:** número de categorías distintas hacia las que tiene enlaces.
- **Vecinos distintos:** número de categorías relacionadas en al menos un sentido, sin contar dos veces las relaciones bidireccionales.
- **Centralidad normalizada:** C(i) = d(i) / (n − 1), donde d(i) es el número de vecinos distintos y n el número de categorías seleccionadas.
- **Grado ponderado:** suma de las intensidades simétricas W(i,j).

El programa genera clasificaciones independientes por número de vecinos y grado ponderado. Las categorías empatadas conservan el mismo puesto. La centralidad siempre se interpreta respecto del subgrafo seleccionado y no necesariamente de todas las categorías del dataset.

## Requisitos

- Compilador C++ compatible con el estándar C++11, como GCC/MinGW-w64.
- Visual Studio Code u otro editor con terminal.
- CMake 3.16 o superior (opcional).
- Python 3 (solo para generar el dataset externo).
- Memoria y almacenamiento suficientes para el conjunto de datos utilizado.

No se requieren bibliotecas externas de C++.

## Compilación y ejecución

Abrir en Visual Studio Code la carpeta que contiene main.cpp y Experimentos.cpp. En Windows, utilizar la terminal de PowerShell.

### Programa interactivo

~~~powershell
g++ -std=c++11 -O2 main.cpp Grafo.cpp NumeroMinimoClics.cpp ProximidadTematica.cpp RelacionesTematicas.cpp ConexionesPrincipales.cpp -o wikipedia.exe
~~~

Ejecutar las pruebas incluidas:

~~~powershell
.\wikipedia.exe --pruebas
~~~

Iniciar el menú:

~~~powershell
.\wikipedia.exe
~~~

Si el dataset se encuentra en otra carpeta, indicar su ruta:

~~~powershell
.\wikipedia.exe "C:\ruta\dataset_wikipedia"
~~~

### Programa de experimentos

~~~powershell
g++ -std=c++11 -O2 Experimentos.cpp Grafo.cpp NumeroMinimoClics.cpp ProximidadTematica.cpp RelacionesTematicas.cpp ConexionesPrincipales.cpp -o experimentos.exe
~~~

También se puede utilizar el archivo por lotes:

~~~powershell
.\compilar_experimentos.bat
~~~

**Importante:** no compilar main.cpp y Experimentos.cpp juntos, ya que cada archivo contiene su propia función main(). Tampoco es necesario utilizar el ejecutable antiguo incluido en el ZIP: es preferible compilar una nueva versión.

### Compilación alternativa con CMake

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
~~~

En Linux, se pueden utilizar los mismos comandos g++ anteriores suprimiendo la extensión .exe de los nombres de salida y ejecutando los programas con ./wikipedia o ./experimentos. Los ejecutables de CMake se encuentran en build o en un subdirectorio de configuración, según el generador empleado.

## Uso del programa interactivo

~~~text
1. Numero minimo de clics
2. Proximidad tematica
3. Relaciones tematicas
4. Conexiones principales (Prim)
5. Centralidad de categorias
0. Salir
~~~

| Opción | Datos de entrada | Resultado |
| --- | --- | --- |
| 1 | Dos títulos exactos de artículos. | Número mínimo de clics y camino encontrado. |
| 2 | Dos nombres exactos de categorías diferentes. | Medias de distancia y porcentajes de alcanzabilidad. |
| 3 | Entre 2 y 100 nombres de categorías distintas. | Matriz de relaciones dirigidas y estadísticas de centralidad. |
| 4 | Entre 2 y 100 nombres de categorías distintas. | Conexiones del árbol o bosque de máxima intensidad. |
| 5 | Entre 2 y 100 nombres de categorías distintas. | Clasificación por centralidad de grado y grado ponderado. |

Ejemplo de uso de la opción 1, si los títulos están presentes en el dataset:

~~~text
1
Matemáticas
Física
~~~

Para las opciones 2 a 5, introducir los nombres de categorias.csv, no necesariamente los títulos de articulos.csv. Respetar mayúsculas, tildes y espacios. Si la consola de Windows presenta problemas de codificación, probar con chcp 65001.

## Automatización de experimentos

La sintaxis del ejecutable es:

~~~text
experimentos.exe [dataset] [rapido|completo] [semilla] [lista_categorias.txt]
~~~

Ejemplos en PowerShell:

~~~powershell
.\experimentos.exe ".\dataset_wikipedia" rapido 42
.\experimentos.exe ".\dataset_wikipedia" completo 42
~~~

| Parámetro | Modo rápido | Modo completo |
| --- | ---: | ---: |
| Orígenes para clics | 5 | 10 |
| Destinos por origen | 4 | 10 |
| Pares de artículos para clics | 20 | 100 |
| Pares de categorías para proximidad | 3 | 10 |
| Orígenes por comparación de proximidad | 3 | 10 |
| Destinos por grupo de proximidad | 20 | 100 |
| Categorías para relaciones, grados y Prim | Hasta 10 | Hasta 50 |

Las cantidades son máximos de muestreo; pueden reducirse si no hay suficientes elementos. Por defecto, se seleccionan categorías elegibles con al menos 100 artículos; si no existen dos, se intenta con categorías de al menos dos artículos.

Para indicar categorías concretas, crear un archivo UTF-8 con un nombre exacto por línea y ejecutar:

~~~powershell
.\experimentos.exe ".\dataset_wikipedia" completo 42 categorias_experimentos.txt
~~~

La lista mantiene su orden hasta el límite del modo. Las categorías repetidas se eliminan y las excluidas por el filtro se omiten.

Para repetir los experimentos utilizando cinco semillas:

~~~powershell
42..46 | ForEach-Object {
    .\experimentos.exe ".\dataset_wikipedia" completo $_
}
~~~

## Resultados

Los experimentos generan archivos en el directorio desde el que se inicia el ejecutable, con el prefijo `resultados_filtrados_<modo>_<semilla>_`. Por ejemplo, `resultados_filtrados_completo_42_centralidad.csv`.

| Sufijo | Contenido |
| --- | --- |
| resumen.csv | Información del dataset, configuración, tiempos y métricas globales. |
| clics.csv | Pares de artículos, identificadores, distancias y alcanzabilidad. |
| tiempos_bfs.csv | Tiempo de BFS por origen. |
| histograma_clics.csv | Frecuencia de las distancias y de los destinos no alcanzables (-1). |
| proximidad.csv | Distancias medias, alcanzabilidad, tamaños de muestra y tiempos. |
| muestras_proximidad.csv | Identificadores de los artículos utilizados en cada comparación. |
| categorias.csv | Categorías seleccionadas, orden e identificadores. |
| categorias_excluidas.csv | Categorías excluidas y motivo del filtrado. |
| relaciones.csv | Número de enlaces y densidad para cada par dirigido distinto. |
| centralidad.csv | Grados de entrada y salida, vecinos distintos, centralidad normalizada, grado ponderado y puestos. |
| prim.csv | Conexiones principales del árbol o bosque generado. |
| prim_resumen.csv | Componentes, número de aristas, intensidad total y tiempo de ejecución. |

Los archivos pueden abrirse con Excel, Python o R para realizar análisis estadísticos, construir gráficos y redactar los resultados del trabajo. Repetir el mismo modo y semilla en la misma carpeta sobrescribe los archivos correspondientes.

## Complejidad y limitaciones

Sea V el número de artículos, E el número de hipervínculos y n el número de categorías seleccionadas.

| Operación | Complejidad temporal |
| --- | --- |
| BFS | O(V + E) por recorrido completo. |
| Proximidad temática | O(r · (V + E)) para r recorridos, más la selección de muestras. |
| Construcción del grafo de categorías | Depende de los enlaces y del producto de las pertenencias a categorías de sus extremos; añade la inicialización de matrices de tamaño n². |
| Cálculo de grados y clasificación | O(n² + n log n). |
| Prim matricial | O(n²) para un grafo conexo; el bosque puede añadir exploraciones de raíces. |

El grafo de artículos utiliza listas de adyacencia y las relaciones de categorías se almacenan en matrices densas de espacio cuadrático O(n²). El consumo real de memoria depende también de los títulos, mapas, pertenencias y datos auxiliares.

**Esta versión del código** limita las relaciones temáticas automatizadas a 50 categorías en modo completo y las consultas interactivas a 100 categorías. No incluye el modo de centralidad exclusivo utilizado en las simulaciones ampliadas de 3.000 y 6.000 categorías. Para reproducir esos experimentos es necesario utilizar la versión de automatización preparada específicamente para ellos.

La existencia de una componente conexa en Prim se refiere al grafo simetrizado; no demuestra que el grafo dirigido sea fuertemente conexo. Los resultados de muestras o simulaciones sintéticas no se deben presentar como mediciones de Wikipedia real.

## Pruebas

El ejecutable interactivo incorpora pruebas mediante `--pruebas` para verificar (compilar sin `-DNDEBUG` para mantener activas las aserciones):

- Representación del grafo y búsqueda de caminos mínimos.
- Casos de destino inalcanzable y distancia cero.
- Comparación de proximidad temática.
- Construcción y normalización de relaciones.
- Prim con varias componentes.
- Grados, empates, centralidad, categorías aisladas y casos de matrices vacías.
- Filtrado de categorías administrativas y lectura de CSV con comillas.

El código se ha compilado con g++ en C++11 y se han contrastado los resultados de los modos rápido y completo sobre un dataset sintético de 120.000 artículos mediante cálculos independientes.

## Reproducibilidad

Para documentar adecuadamente una ejecución, registrar el idioma y la fecha del volcado de Wikipedia, la versión del código, la semilla, el modo, las categorías analizadas y las condiciones de filtrado. Los tiempos dependen del hardware y no deben compararse sin indicar el entorno de ejecución.

Para publicar el código en GitHub se recomienda mantener los archivos fuente y la documentación bajo control de versiones, y excluir los datasets voluminosos, ejecutables compilados y resultados regenerables. El ZIP original no contiene una licencia; si se va a publicar el repositorio, puede añadirse una licencia elegida por sus autores.
