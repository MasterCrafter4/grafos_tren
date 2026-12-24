#include "horario.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>

using namespace std;

// Lee una fila de los CSV generados por limpiar_grafos.py.
bool separar(string linea, string campos[], int n) {
    if (!linea.empty() && linea.back() == '\r') {
        linea.pop_back();
    }
    istringstream entrada(linea);
    for (int i = 0; i < n; i++) {
        if (!getline(entrada, campos[i], ';')) {
            return false;
        }
    }
    return entrada.eof();
}

bool Horario::leerViajes(string fichero) {
    ifstream entrada(fichero);
    string linea, campos[7];
    getline(entrada, linea);

    while (getline(entrada, linea)) {
        if (!separar(linea, campos, 7) || campos[0] != to_string(viajes.size()) ||
            campos[6] != "2") {
            return false;
        }
        Viaje nuevo;
        nuevo.red = campos[1];
        nuevo.ruta = campos[4];
        nuevo.linea = campos[5];
        viajes.push_back(nuevo);
    }
    return entrada.eof() && !viajes.empty();
}

// Las reglas de este lote son de tipo 2 y no dependen del trip_id.
bool Horario::leerCambios(string fichero) {
    ifstream entrada(fichero);
    string linea, campos[8];
    getline(entrada, linea);
    reglas.resize(red.numElem());

    while (getline(entrada, linea)) {
        Transbordo nuevo;
        int destino;
        if (!separar(linea, campos, 8) || campos[6] != "2" ||
            !campos[4].empty() || !campos[5].empty() ||
            !(istringstream(campos[0]) >> nuevo.origen) ||
            !(istringstream(campos[1]) >> destino) ||
            !(istringstream(campos[7]) >> nuevo.minimo) ||
            nuevo.origen < 0 || nuevo.origen >= red.numElem() ||
            destino < 0 || destino >= red.numElem() || nuevo.minimo <= 0) {
            return false;
        }
        nuevo.rutaDe = campos[2];
        nuevo.rutaA = campos[3];
        if (nuevo.origen != destino && (!nuevo.rutaDe.empty() || !nuevo.rutaA.empty())) {
            return false;
        }
        reglas[destino].push_back(nuevo);
    }
    return entrada.eof();
}

// Guarda cada horario y añade la conexión al grafo sin horarios.
bool Horario::leerTramos(string fichero) {
    ifstream entrada(fichero);
    string linea;
    getline(entrada, linea);
    vector<int> anterior(viajes.size(), -1);
    int salida = 0;

    while (getline(entrada, linea)) {
        Tramo t;
        int duracion, subir, bajar;
        char sobra;
        int leidos = sscanf(linea.c_str(), "%d;%d;%d;%d;%d;%d;%d;%d;%d %c",
                            &t.origen, &t.destino, &t.salida, &t.llegada, &duracion,
                            &t.viaje, &t.secuencia, &subir, &bajar, &sobra);
        if (leidos != 9 || t.origen < 0 || t.origen >= red.numElem() ||
            t.destino < 0 || t.destino >= red.numElem() ||
            t.viaje < 0 || t.viaje >= (int) viajes.size() ||
            t.salida < salida || t.llegada < t.salida || t.llegada >= limite() ||
            duracion != t.llegada - t.salida || subir < 0 || subir > 1 ||
            bajar < 0 || bajar > 1) {
            return false;
        }
        salida = t.salida;
        t.subir = subir;
        t.bajar = bajar;

        // El siguiente número de secuencia puede saltarse posiciones.
        t.anterior = anterior[t.viaje];
        if (t.anterior != -1) {
            Tramo& a = tramos[t.anterior];
            if (a.destino != t.origen || a.llegada > t.salida ||
                a.secuencia >= t.secuencia) {
                return false;
            }
        }
        anterior[t.viaje] = tramos.size();
        tramos.push_back(t);
        red.insertar(t.origen, t.destino, duracion);
    }
    return entrada.eof() && !tramos.empty();
}

bool Horario::leer(string carpeta) {
    carpeta += "/";
    ifstream entrada(carpeta + "resumen.csv");
    string linea, campos[5];
    getline(entrada, linea);
    int total = 0;
    while (getline(entrada, linea)) {
        int n, c;
        if (!separar(linea, campos, 5) || !(istringstream(campos[1]) >> n) ||
            !(istringstream(campos[2]) >> c) || n < 0 || c < 0) {
            return false;
        }
        dias.push_back(campos[0]);
        total += n + c;
    }
    if (dias.empty() || !red.leer(carpeta + "vertices.csv") ||
        !leerViajes(carpeta + "viajes.csv") || !leerCambios(carpeta + "transbordos.csv")) {
        cerr << "Revisa resumen, vertices, viajes y transbordos." << '\n';
        return false;
    }
    tramos.reserve(total);
    if (!leerTramos(carpeta + "aristas.csv") || (int) tramos.size() != total) {
        cerr << "Revisa aristas.csv tras " << tramos.size() << " filas." << '\n';
        return false;
    }

    padre.resize(tramos.size());
    return true;
}

Grafo& Horario::getGrafo() {
    return red;
}

int Horario::limite() {
    return dias.size() * 86400;
}
