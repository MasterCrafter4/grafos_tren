#include "grafo.h"
#include <iostream>
#include <fstream>
#include <set>

using namespace std;

const int INFINITO = 1000000000;

Arco::Arco(int nuevoDestino, int nuevoCoste) {
    destino = nuevoDestino;
    coste = nuevoCoste;
}

Grafo::Grafo() {
    murcia = -1;
    contador = 0;
}

// Crea una lista de sucesores por cada estación.
bool Grafo::leer(string fichero) {
    ifstream entrada(fichero);
    string linea;
    getline(entrada, linea);

    while (getline(entrada, linea)) {
        Estacion nueva;
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }
        if (!nueva.leer(linea, numElem())) {
            return false;
        }
        if (nueva.esMurcia()) {
            if (murcia != -1) {
                return false;
            }
            murcia = numElem();
        }
        estaciones.push_back(nueva);
    }

    lista.resize(numElem());
    return murcia != -1 && entrada.eof();
}

// Si el arco ya existe, conserva la menor duración.
void Grafo::insertar(int origen, int destino, int duracion) {
    list<Arco>::iterator it = lista[origen].begin();
    while (it != lista[origen].end() && it->destino != destino) {
        it++;
    }

    if (it == lista[origen].end()) {
        lista[origen].push_back(Arco(destino, duracion));
        contador++;
    }
    else if (duracion < it->coste) {
        it->coste = duracion;
    }
}

int Grafo::numElem() {
    return estaciones.size();
}

int Grafo::getMurcia() {
    return murcia;
}

Estacion& Grafo::estacion(int id) {
    return estaciones[id];
}

void Grafo::candidatas() {
    for (int i = 0; i < numElem(); i++) {
        if (!estaciones[i].getCiudad().empty() || i == murcia) {
            estaciones[i].mostrar();
        }
    }
}

void Grafo::resumen() {
    set<string> ciudades;
    int candidatas = 0;
    for (int i = 0; i < numElem(); i++) {
        string ciudad = estaciones[i].getCiudad();
        if (!ciudad.empty()) {
            ciudades.insert(ciudad);
            candidatas++;
        }
    }
    cout << numElem() << " estaciones y " << contador << " arcos dirigidos" << '\n';
    cout << ciudades.size() << " ciudades candidatas en " << candidatas << " estaciones" << '\n';
    cout << "Salida y regreso: " << estaciones[murcia].getNombre() << '\n';
}

// BPA: la primera visita fija el número mínimo de tramos.
void Grafo::bpa(int origen, vector<int>& D, vector<int>& P) {
    D.assign(numElem(), INFINITO);
    P.assign(numElem(), -1);
    list<int> cola;
    D[origen] = 0;
    cola.push_back(origen);

    while (!cola.empty()) {
        int v = cola.front();
        cola.pop_front();
        list<Arco>::iterator it = lista[v].begin();
        while (it != lista[v].end()) {
            int w = it->destino;
            if (D[w] == INFINITO) {
                D[w] = D[v] + 1;
                P[w] = v;
                cola.push_back(w);
            }
            else if (D[w] == D[v] + 1 && v < P[w]) {
                // A igual número de tramos, elegimos el predecesor de menor id.
                P[w] = v;
            }
            it++;
        }
    }
}

// DIJKSTRA: D guarda el coste, P el anterior y S los vértices escogidos.
void Grafo::dijkstra(int origen, vector<int>& D, vector<int>& P) {
    vector<bool> S(numElem(), false);
    D.assign(numElem(), INFINITO);
    P.assign(numElem(), -1);
    D[origen] = 0;

    for (int i = 0; i < numElem(); i++) {
        int v = -1;
        // A igual coste se fija primero el menor id. Solo se relaja si mejora.
        int minimo = INFINITO;
        for (int j = 0; j < numElem(); j++) {
            if (!S[j] && D[j] < minimo) {
                v = j;
                minimo = D[j];
            }
        }
        if (v == -1) {
            return;
        }

        S[v] = true;
        list<Arco>::iterator it = lista[v].begin();
        while (it != lista[v].end()) {
            int w = it->destino;
            if (!S[w] && D[v] + it->coste < D[w]) {
                D[w] = D[v] + it->coste;
                P[w] = v;
            }
            it++;
        }
    }
}
