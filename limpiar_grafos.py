#!/usr/bin/env python3
"""AED1 T3.1. Preprocesamiento de Renfe para un grafo temporal dirigido.

Python 3.9+, sin dependencias. Ejecutar python3 limpiar_grafos.py ~/grafos
Entrada: estaciones.csv y los TXT de google_transit y fomento_transit.
Se admiten los prefijos nacional_ y cercanias_. Salida: CSV UTF-8 separados por ';'.
Los algoritmos de búsqueda y la evaluación de visitas se reservan para C++.
Código elaborado con ayuda de ChatGPT.
"""
import argparse
import csv
import unicodedata
from collections import Counter, defaultdict
from datetime import date, timedelta
from functools import lru_cache
from pathlib import Path

INICIO, FIN = date(2026, 12, 23), date(2027, 1, 6)
DIA = 86400
MURCIA = "61200"
SEMANA = "monday tuesday wednesday thursday friday saturday sunday".split()
REDES = {"N": ("google_transit", "nacional"), "C": ("fomento_transit", "cercanias")}
# Selección editable. Solo etiqueta municipios, nunca elimina nodos de enlace.
CIUDADES = (
    "A Coruña|Santiago de Compostela|Vigo|Lugo|Ourense|Oviedo|Gijón|Santander|"
    "Bilbao|San Sebastián|Vitoria|Pamplona|Logroño|León|Burgos|Palencia|"
    "Valladolid|Zaragoza|Huesca|Lleida|Girona|Barcelona"
).split("|")
ALIAS = {c.upper(): c for c in CIUDADES}
ALIAS.update({"CORUÑA (A)": "A Coruña", "DONOSTIA/SAN SEBASTIÁN": "San Sebastián",
              "VITORIA-GASTEIZ": "Vitoria", "PAMPLONA/IRUÑA": "Pamplona"})


def archivo(base, red, tabla):
    carpeta, prefijo = REDES[red]
    ruta = base / carpeta / f"{prefijo}_{tabla}.txt"
    if ruta.exists():
        return ruta
    return base / carpeta / f"{tabla}.txt"


def leer(ruta):
    """El catálogo original usa Windows-1252, los GTFS usan UTF-8."""
    catalogo = ruta.suffix == ".csv"
    codificacion = "utf-8-sig"
    if catalogo:
        try:
            ruta.read_text(encoding=codificacion)
        except UnicodeDecodeError:
            codificacion = "cp1252"
    with ruta.open(encoding=codificacion, newline="") as f:
        lector = csv.reader(f, delimiter=";" if catalogo else ",")
        cab = [x.strip() for x in next(lector)]
        for n, fila in enumerate(lector, 2):
            if len(fila) != len(cab):
                raise ValueError(f"{ruta.name}, fila irregular {n}")
            yield dict(zip(cab, (unicodedata.normalize("NFC", x.strip()) for x in fila)))


def indice(ruta, clave):
    tabla = {}
    for fila in leer(ruta):
        k = fila[clave]
        if not k or k in tabla:
            raise ValueError(f"{ruta.name}: clave inválida o repetida {k}")
        tabla[k] = fila
    return tabla


def guardar(destino, nombre, campos, filas):
    with (destino / (nombre + ".csv")).open("w", encoding="utf-8", newline="") as f:
        escritor = csv.writer(f, delimiter=";", lineterminator="\n")
        escritor.writerow(campos.split())
        escritor.writerows(filas)


def estaciones(base):
    catalogo = indice(base / "estaciones.csv", "CODIGO")
    datos, por_red = {}, {}
    for red in REDES:
        tabla = indice(archivo(base, red, "stops"), "stop_id")
        por_red[red] = set(tabla)
        for codigo, fila in tabla.items():
            lat, lon = float(fila["stop_lat"]), float(fila["stop_lon"])
            if not (-90 <= lat <= 90 and -180 <= lon <= 180):
                raise ValueError(f"Coordenadas inválidas en {codigo}")
            c = catalogo.get(codigo, {})
            if c and (float(c["LATITUD"]), float(c["LONGITUD"])) != (lat, lon):
                raise ValueError(f"Coordenadas distintas en catálogo para {codigo}")
            municipio = c.get("POBLACION", "")
            info = (fila["stop_name"], lat, lon, municipio, c.get("PROVINCIA", ""),
                    c.get("PAIS", ""), ALIAS.get(municipio.upper(), ""))
            if codigo in datos and datos[codigo] != info:
                raise ValueError(f"Estación incompatible entre redes: {codigo}")
            datos[codigo] = info
    return datos, por_red


def calendario(base, red, inicio, fin):
    """Días relativos al inicio. Incluye la víspera para trenes nocturnos."""
    dias = range(-1, (fin - inicio).days + 1)
    fechas = {(inicio + timedelta(days=i)).strftime("%Y%m%d"): i for i in dias}
    activos = {}
    for clave, fila in indice(archivo(base, red, "calendar"), "service_id").items():
        activos[clave] = {
            i for fecha, i in fechas.items()
            if fila["start_date"] <= fecha <= fila["end_date"]
            and fila[SEMANA[(inicio.weekday() + i) % 7]] == "1"
        }
    cambios = archivo(base, red, "calendar_dates")
    if red == "N" or cambios.exists():
        vistos = set()
        for fila in leer(cambios):
            servicio, fecha = fila["service_id"], fila["date"]
            tipo = fila["exception_type"]
            if (servicio, fecha) in vistos or tipo not in ("1", "2"):
                raise ValueError(f"Excepción inválida: {servicio} {fecha}")
            vistos.add((servicio, fecha))
            conjunto = activos.setdefault(servicio, set())
            if fecha in fechas:
                if tipo == "1":
                    conjunto.add(fechas[fecha])
                else:
                    conjunto.discard(fechas[fecha])
    return {k: sorted(v) for k, v in activos.items()}


@lru_cache(maxsize=100000)
def segundos(hora):
    # 24:10:00 pertenece al día siguiente. No reducir las horas módulo 24.
    h, m, s = map(int, hora.split(":"))
    if not (0 <= h < 48 and 0 <= m < 60 and 0 <= s < 60):
        raise ValueError(f"Hora fuera del intervalo admitido: {hora}")
    return h * 3600 + m * 60 + s


def procesar_red(base, red, paradas, args, viajes, tramos, descartes):
    activos = calendario(base, red, args.inicio, args.fin)
    limite = ((args.fin - args.inicio).days + 1) * DIA
    rutas = indice(archivo(base, red, "routes"), "route_id")
    seleccion = {}
    for t, v in indice(archivo(base, red, "trips"), "trip_id").items():
        ruta = v["route_id"]
        modo = rutas[ruta]["route_type"]
        dias = activos[v["service_id"]]
        if dias and (modo == "2" or (modo == "3" and args.incluir_bus)):
            seleccion[t] = (ruta, modo, dias)

    # La tabla no está ordenada por viaje. Solo retenemos las plantillas útiles.
    eventos = defaultdict(list)
    total = 0
    for fila in leer(archivo(base, red, "stop_times")):
        total += 1
        t = fila["trip_id"]
        if t not in seleccion:
            continue
        k = fila["stop_id"]
        if k not in paradas:
            raise ValueError(f"{red} {t}: estación desconocida {k}")
        llegada = segundos(fila["arrival_time"])
        salida = segundos(fila["departure_time"])
        if llegada > salida:
            raise ValueError(f"{red} {t}: salida anterior a llegada")
        subir = int(fila.get("pickup_type", "") or 0)
        bajar = int(fila.get("drop_off_type", "") or 0)
        eventos[t].append((int(fila["stop_sequence"]), k, llegada, salida, subir, bajar))

    cuenta = Counter()
    for t, (ruta, modo, dias) in sorted(seleccion.items()):
        lista = sorted(eventos.pop(t, []))
        if len(lista) < 2:
            for d in dias:
                if d >= 0:
                    descartes.append((red, t, args.inicio + timedelta(days=d), len(lista)))
            continue
        # Dos posiciones consecutivas pueden tener números de secuencia no contiguos.
        for a, b in zip(lista, lista[1:]):
            if a[0] == b[0] or a[3] > b[2]:
                raise ValueError(f"{red} {t}: secuencia repetida o tiempo decreciente")
        for d in dias:
            viaje = len(viajes)
            antes = len(tramos)
            for a, b in zip(lista, lista[1:]):
                salida, llegada = d * DIA + a[3], d * DIA + b[2]
                if 0 <= salida <= llegada < limite:
                    # Conservar también los tramos de paso sin subida o bajada.
                    tramos.append((salida, llegada, viaje, a[0], a[1], b[1],
                                   int(a[4] == 0), int(b[5] == 0)))
                    cuenta["tiempo_cero"] += salida == llegada
            if len(tramos) > antes:
                fecha = args.inicio + timedelta(days=d)
                viajes.append((viaje, red, t, fecha, ruta, rutas[ruta]["route_short_name"], modo))
                cuenta["viajes"] += 1
                cuenta["tramos"] += len(tramos) - antes
    print(f"{red}: {total} paradas leídas, {dict(cuenta)}")


def exportar(args, datos, viajes, tramos, descartes):
    codigos = sorted({t[4] for t in tramos} | {t[5] for t in tramos})
    ids = {k: i for i, k in enumerate(codigos)}
    if MURCIA not in ids:
        raise ValueError("No hay servicio en Murcia del Carmen para este intervalo.")
    reglas = []
    for r in leer(archivo(args.entrada, "C", "transfers")):
        a, b = r["from_stop_id"], r["to_stop_id"]
        if a in ids and b in ids:
            reglas.append((ids[a], ids[b], r["from_route_id"], r["to_route_id"],
                           r["from_trip_id"], r["to_trip_id"], r["transfer_type"],
                           r["min_transfer_time"]))

    dias = [args.inicio + timedelta(days=d) for d in range((args.fin - args.inicio).days + 1)]
    resumen = [[f, 0, 0, 0, 0] for f in dias]
    tramos.sort()
    for s, l, v, _, a, b, sube, baja in tramos:
        resumen[s // DIA][1 if viajes[v][1] == "N" else 2] += 1
        if a == MURCIA and sube:
            resumen[s // DIA][3] += 1
        if b == MURCIA and baja:
            resumen[l // DIA][4] += 1

    out = args.salida
    out.mkdir(parents=True, exist_ok=False)
    guardar(out, "vertices", "id codigo nombre lat lon municipio provincia pais candidata es_murcia",
            ((ids[k], k, *datos[k], int(k == MURCIA)) for k in codigos))
    guardar(out, "aristas", "origen destino salida_s llegada_s duracion_s viaje secuencia subir bajar",
            ((ids[a], ids[b], s, l, l-s, v, sec, u, w) for s,l,v,sec,a,b,u,w in tramos))
    guardar(out, "viajes", "viaje red trip_id fecha_servicio ruta linea route_type", viajes)
    guardar(out, "transbordos", "origen destino ruta_de ruta_a trip_de trip_a tipo minimo_s", reglas)
    guardar(out, "descartes", "red trip_id fecha_servicio num_paradas", descartes)
    guardar(out, "resumen", "fecha tramos_N tramos_C salidas_murcia llegadas_murcia", resumen)
    print(f"{len(ids)} vértices, {len(tramos)} aristas, {len(viajes)} viajes con tramos.")
    print(f"Murcia del Carmen: vértice {ids[MURCIA]}. Descartados por falta de paradas: {len(descartes)}.")
    print(f"Salida: {out.resolve()}")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("entrada", nargs="?", type=Path, default=Path.home() / "grafos")
    p.add_argument("--salida", type=Path, default=Path("datos_grafo"), help="Directorio nuevo")
    p.add_argument("--inicio", type=date.fromisoformat, default=INICIO)
    p.add_argument("--fin", type=date.fromisoformat, default=FIN)
    p.add_argument("--incluir-bus", action="store_true", help="Añadir rutas GTFS de tipo 3")
    args = p.parse_args()
    if args.fin < args.inicio or args.salida.exists():
        p.error("Comprueba las fechas y usa --salida con una carpeta que aún no exista.")
    datos, paradas = estaciones(args.entrada)
    viajes, tramos, descartes = [], [], []
    for red in REDES:
        procesar_red(args.entrada, red, paradas[red], args, viajes, tramos, descartes)
    exportar(args, datos, viajes, tramos, descartes)


if __name__ == "__main__":
    main()
