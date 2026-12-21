#!/usr/bin/env python3
"""Genera un grafo de artículos desde volcados SQL oficiales de Wikimedia."""
import argparse
import csv
import gzip
import json
import re
import time
from pathlib import Path
from urllib.request import Request, urlopen
import shutil

# Tokenizador de tuplas SQL de mysqldump: respeta comas y comillas escapadas.
TOKEN = re.compile(rb"\s*('(?:[^'\\]|\\.)*'|NULL|0x[0-9a-fA-F]+|-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*([,)])")
ESC = {ord('0'): b'\0', ord('n'): b'\n', ord('r'): b'\r', ord('t'): b'\t', ord('b'): b'\b', ord('Z'): b'\x1a'}
def decode(v):
    if v == b'NULL': return None
    if v.startswith(b"'"):
        return re.sub(rb'\\(.)', lambda m: ESC.get(m[1][0], m[1]), v[1:-1], flags=re.S)
    if v.startswith(b'0x'): return bytes.fromhex(v[2:].decode())
    try: return int(v)
    except ValueError: return float(v)

def rows(path, fields):
    """Lee volcados SQL con sentencias INSERT de una o varias líneas."""
    columns = []
    indices = None
    en_insert = False
    espera_tupla = True

    with gzip.open(path, 'rb') as f:
        for numero, raw in enumerate(f, 1):
            if indices is None:
                m = re.match(rb'\s+`([^`]+)`\s+', raw)
                if m:
                    columns.append(m[1].decode())

            line = raw.strip()
            pos = 0

            if not en_insert:
                if not line.startswith(b'INSERT INTO '):
                    continue

                if indices is None:
                    missing = set(fields) - set(columns)
                    if missing:
                        raise ValueError(f'{path}: columnas ausentes {missing}')
                    indices = {
                        columns.index(x): i for i, x in enumerate(fields)
                    }

                m = re.match(rb'INSERT INTO\s+`[^`]+`\s+VALUES\b', line)
                if not m:
                    raise ValueError(f'{path}:{numero}: INSERT no reconocido')

                pos = m.end()
                en_insert = True
                espera_tupla = True

            while pos < len(line):
                if line[pos:pos+1].isspace():
                    pos += 1
                    continue

                if not espera_tupla:
                    if line[pos:pos+1] == b';':
                        en_insert = False
                        break

                    if line[pos:pos+1] != b',':
                        raise ValueError(f'{path}:{numero}: separador SQL incorrecto')

                    pos += 1
                    espera_tupla = True
                    continue

                if line[pos:pos+1] != b'(':
                    raise ValueError(f'{path}:{numero}: se esperaba una tupla')

                pos += 1
                row = [None] * len(fields)
                col = 0

                while True:
                    m = TOKEN.match(line, pos)
                    if not m:
                        raise ValueError(
                            f'{path}:{numero}: SQL no reconocido: '
                            f'{line[pos:pos+60]!r}'
                        )

                    if col in indices:
                        row[indices[col]] = decode(m[1])

                    col += 1
                    pos = m.end()
                    if m[2] == b')':
                        break

                if col != len(columns):
                    raise ValueError(f'{path}:{numero}: número de columnas inesperado')

                yield row
                espera_tupla = False

    if en_insert:
        raise ValueError(f'{path}: INSERT sin terminar')

    if indices is None and not set(fields).issubset(columns):
        raise ValueError(f'Esquema no reconocido en {path}')

def schema(path):
    with gzip.open(path, 'rb') as f:
        return schema_read(f)

def schema_read(f):
    cols = set()
    for line in f:
        if line.startswith(b'INSERT INTO '): break
        m = re.match(rb'\s+`([^`]+)`\s+', line)
        if m: cols.add(m[1].decode())
    return cols

def download(url, path):
    if path.exists(): return
    temp = path.with_suffix(path.suffix + '.part')
    for attempt in range(3):
        try:
            print('Descargando', url, flush=True)
            with urlopen(Request(url, headers={'User-Agent': 'WikipediaGraphResearch/1.0 (academic dataset builder)'}), timeout=120) as r, temp.open('wb') as f:
                shutil.copyfileobj(r, f, length=1024*1024)
                if r.headers.get('Content-Length') and f.tell() != int(r.headers['Content-Length']):
                    raise IOError('Descarga incompleta')
            temp.replace(path)
            return
        except Exception:
            if attempt == 2: raise
            time.sleep(5 * (attempt+1))

def title_text(b): return b.decode('utf-8').replace('_', ' ')

def build(files, out, wiki, date):
    print('1/5: artículos y redirecciones', flush=True)
    names = {}
    dense = {}
    titles = {}
    redirects = {}
    for pid, ns, title, red in rows(files['page'], ['page_id','page_namespace','page_title','page_is_redirect']):
        if ns != 0: continue
        if red: redirects[title] = pid
        else:
            idx = len(dense)
            dense[pid] = idx
            titles[title] = idx
            names[idx] = (pid, title)
    with (out/'articulos.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f); w.writerow(['id','titulo','page_id'])
        w.writerows((i,title_text(t),pid) for i,(pid,t) in names.items())
    del names
    redirect_dest = {}
    for pid, ns, title, interwiki in rows(files['redirect'], ['rd_from','rd_namespace','rd_title','rd_interwiki']):
        if ns == 0 and not interwiki: redirect_dest[pid] = title
    def resolve(title):
        seen = set()
        while title not in titles:
            pid = redirects.get(title)
            if pid is None or pid in seen: return None
            seen.add(pid)
            title = redirect_dest.get(pid)
            if title is None: return None
        return titles[title]
    print('2/5: destinos de enlaces', flush=True)
    targets, categories = {}, {}
    for tid, ns, title in rows(files['linktarget'], ['lt_id','lt_namespace','lt_title']):
        if ns == 0:
            dest = resolve(title)
            if dest is not None: targets[tid] = dest
        elif ns == 14: categories[tid] = title
    print('3/5: hipervínculos', flush=True)
    modern = 'pl_target_id' in schema(files['pagelinks'])
    fields = ['pl_from','pl_target_id'] if modern else ['pl_from','pl_namespace','pl_title']
    # Mysqldump ordena por clave primaria normalmente; no dependemos de ese orden.
    # Tras resolver redirecciones pueden aparecer aristas duplicadas.
    # SQLite las elimina con una clave primaria en disco, sin guardar todo en RAM.
    import sqlite3
    dbpath = out/'aristas_temporal.sqlite'
    if dbpath.exists(): dbpath.unlink()
    count = 0
    with sqlite3.connect(dbpath) as db:
        db.execute('PRAGMA journal_mode=OFF')
        db.execute('PRAGMA synchronous=OFF')
        db.execute('CREATE TABLE edges (a INTEGER,b INTEGER,PRIMARY KEY(a,b)) WITHOUT ROWID')
        batch = []
        for row in rows(files['pagelinks'], fields):
            a = dense.get(row[0])
            if a is None: continue
            b = targets.get(row[1]) if modern else (resolve(row[2]) if row[1] == 0 else None)
            if b is None or a == b: continue
            batch.append((a,b))
            if len(batch) >= 50000:
                db.executemany('INSERT OR IGNORE INTO edges VALUES (?,?)', batch); db.commit(); batch.clear()
        db.executemany('INSERT OR IGNORE INTO edges VALUES (?,?)', batch); db.commit()
        with (out/'enlaces.csv').open('w', encoding='utf-8', newline='') as f:
            w = csv.writer(f); w.writerow(['origen','destino'])
            for edge in db.execute('SELECT a,b FROM edges ORDER BY a,b'):
                w.writerow(edge); count += 1
    db.close(); dbpath.unlink()
    del targets, titles, redirects, redirect_dest
    print('4/5: categorías', flush=True)
    modern = 'cl_target_id' in schema(files['categorylinks'])
    fields = ['cl_from','cl_target_id'] if modern else ['cl_from','cl_to']
    cat_count = 0
    with (out/'categorias.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f); w.writerow(['id_articulo','categoria'])
        for pid, target in rows(files['categorylinks'], fields):
            a = dense.get(pid)
            cat = categories.get(target) if modern else target
            if a is not None and cat is not None:
                w.writerow([a,title_text(cat)]); cat_count += 1
    print('5/5: estadísticas', flush=True)
    info = {'wiki':wiki,'fecha_volcado':date,'articulos':len(dense),'enlaces':count,'pertenencias_categorias':cat_count,'fuentes':[p.name for p in files.values()], 'criterios':'namespace 0, sin redirecciones como vertices; destinos redirigidos resueltos; sin bucles ni duplicados; categorias directas'}
    (out/'estadisticas.json').write_text(json.dumps(info,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(info,ensure_ascii=False,indent=2))

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--idioma',default='es',help='es, en, fr...')
    p.add_argument('--fecha',default='latest',help='YYYYMMDD o latest')
    p.add_argument('--salida',type=Path,default=Path('dataset_wikipedia'))
    p.add_argument('--solo-local',action='store_true',help='No descargar; usar archivos existentes en volcados/')
    args = p.parse_args()
    wiki = args.idioma.replace('-','_')+'wiki'
    if not re.fullmatch(r'[a-z0-9_]+',wiki) or not re.fullmatch(r'latest|\d{8}',args.fecha): p.error('Idioma o fecha inválidos')
    out = args.salida; out.mkdir(parents=True,exist_ok=True)
    cache = out/'volcados'; cache.mkdir(exist_ok=True)
    files = {}
    for table in ('page','redirect','linktarget','pagelinks','categorylinks'):
        name = f'{wiki}-{args.fecha}-{table}.sql.gz'
        files[table] = cache/name
        if not args.solo_local: download(f'https://dumps.wikimedia.org/{wiki}/{args.fecha}/{name}',files[table])
    build(files,out,wiki,args.fecha)

if __name__ == '__main__': main()
