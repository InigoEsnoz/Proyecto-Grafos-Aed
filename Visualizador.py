from pathlib import Path
import numpy as np
import polars as pl
import matplotlib.pyplot as plt

NODOS_CSV = Path(r"dataset_wikipedia\articulos.csv")
ARISTAS_CSV = Path(r"dataset_wikipedia\enlaces.csv")
SALIDA_PNG = Path("conexiones_grafo_completo.png")

BINS = 1024          # Resolución de la matriz de densidad de conexiones
BATCH_SIZE = 2_000_000


def construir_mapa_ids() -> dict[str, int]:
    nodos = pl.scan_csv(
        NODOS_CSV,
        schema={"id": pl.Utf8, "titulo": pl.Utf8, "page_id": pl.Utf8},
    ).select("id").collect(engine="streaming")

    ids = nodos["id"].to_list()
    return {node_id: idx for idx, node_id in enumerate(ids)}


def acumular_conexiones(id_a_idx: dict[str, int], n_nodos: int) -> np.ndarray:
    # Matriz 2D de densidad: eje X = origen normalizado, eje Y = destino normalizado
    matriz = np.zeros((BINS, BINS), dtype=np.float64)
    escala = (BINS - 1) / max(n_nodos - 1, 1)

    lazy_aristas = pl.scan_csv(
        ARISTAS_CSV,
        schema={"origen": pl.Utf8, "destino": pl.Utf8},
    )

    # Conteo aproximado de filas via streaming en bloques usando slice
    offset = 0
    total_aristas = 0

    while True:
        df = lazy_aristas.slice(offset, BATCH_SIZE).collect(engine="streaming")
        if df.height == 0:
            break

        origenes = df["origen"].to_list()
        destinos = df["destino"].to_list()

        idx_o = [id_a_idx.get(o, -1) for o in origenes]
        idx_d = [id_a_idx.get(d, -1) for d in destinos]

        arr_o = np.asarray(idx_o, dtype=np.int64)
        arr_d = np.asarray(idx_d, dtype=np.int64)
        mask = (arr_o >= 0) & (arr_d >= 0)

        arr_o = arr_o[mask]
        arr_d = arr_d[mask]
        total_aristas += arr_o.size

        # Simetrizar para reflejar grafo no dirigido en el mapa de conexiones
        bx_o = np.clip((arr_o * escala).astype(np.int32), 0, BINS - 1)
        by_d = np.clip((arr_d * escala).astype(np.int32), 0, BINS - 1)

        np.add.at(matriz, (by_d, bx_o), 1.0)
        np.add.at(matriz, (bx_o, by_d), 1.0)

        offset += BATCH_SIZE
        print(f"Procesadas {total_aristas:,} aristas...", end="\r")

    print(f"\nTotal aristas acumuladas: {total_aristas:,}")
    return matriz


def guardar_imagen(matriz: np.ndarray, n_nodos: int) -> None:
    # Escala logarítmica para que se vean tanto hubs como zonas menos densas
    densidad = np.log1p(matriz)

    plt.figure(figsize=(12, 12))
    plt.imshow(densidad, origin="lower", cmap="inferno", aspect="equal")
    plt.colorbar(label="log(1 + conexiones acumuladas)")
    plt.title(f"Mapa de conexiones del grafo completo ({n_nodos:,} nodos)")
    plt.xlabel("Índice normalizado de nodo")
    plt.ylabel("Índice normalizado de nodo")
    plt.tight_layout()
    plt.savefig(SALIDA_PNG, dpi=500)
    print(f"Imagen guardada en: {SALIDA_PNG}")


if __name__ == "__main__":
    id_a_idx = construir_mapa_ids()
    n_nodos = len(id_a_idx)
    matriz = acumular_conexiones(id_a_idx, n_nodos)
    guardar_imagen(matriz, n_nodos)
