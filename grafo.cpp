#include "grafo.h"
#include <iostream>
#include <fstream>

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

void Grafo::sucesores(int origen) {
    list<Arco>::iterator it = lista[origen].begin();
    while (it != lista[origen].end()) {
        cout << it->coste << " s - ";
        estaciones[it->destino].mostrar();
        it++;
    }
    cout << "Total: " << lista[origen].size() << " sucesores" << '\n';
}

// BPP: marca todos los vértices alcanzables desde v.
void Grafo::bpp(int v, vector<bool>& marca) {
    marca[v] = true;
    list<Arco>::iterator it = lista[v].begin();
    while (it != lista[v].end()) {
        if (!marca[it->destino]) {
            bpp(it->destino, marca);
        }
        it++;
    }
}

void Grafo::resumen(int origen) {
    vector<bool> marca(numElem(), false);
    bpp(origen, marca);
    int total = 0;
    for (int i = 0; i < numElem(); i++) {
        if (marca[i]) {
            total++;
        }
    }
    cout << numElem() << " estaciones y " << contador << " arcos dirigidos" << '\n';
    cout << "BPP desde " << estaciones[origen].getNombre() << ": " << total
         << " estaciones alcanzables, incluido el origen" << '\n';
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

int Grafo::coste(int origen, int destino) {
    list<Arco>::iterator it = lista[origen].begin();
    while (it != lista[origen].end() && it->destino != destino) {
        it++;
    }
    if (it == lista[origen].end()) {
        return INFINITO;
    }
    return it->coste;
}

// Reconstruye el camino desde el destino hasta el origen.
void Grafo::camino(int origen, int destino, bool anchura) {
    vector<int> D, P;
    if (anchura) {
        bpa(origen, D, P);
    }
    else {
        dijkstra(origen, D, P);
    }
    if (D[destino] == INFINITO) {
        cout << "Sin camino" << '\n';
        return;
    }

    list<int> recorrido;
    int actual = destino;
    int tiempo = anchura ? 0 : D[destino];
        while (actual != origen) {
            recorrido.push_front(actual);
            if (anchura) {
                tiempo += coste(P[actual], actual);
            }
        actual = P[actual];
    }
    cout << "Sin horarios: " << recorrido.size()
         << (recorrido.size() == 1 ? " tramo, " : " tramos, ")
         << tiempo << " s de movimiento" << '\n';
    estaciones[origen].mostrar();
    list<int>::iterator it = recorrido.begin();
    while (it != recorrido.end()) {
        estaciones[*it].mostrar();
        it++;
    }
}

// Compara los dos caminos para cada estación candidata.
void Grafo::comparar(int origen) {
    vector<int> B, PB, D, P;
    bpa(origen, B, PB);
    dijkstra(origen, D, P);

    cout << "id;ciudad;bpa_tramos;bpa_s;dijkstra_tramos;dijkstra_s" << '\n';
    for (int i = 0; i < numElem(); i++) {
        if (!estaciones[i].getCiudad().empty()) {
            cout << i << ";" << estaciones[i].getCiudad() << ";";
            if (B[i] == INFINITO) {
                cout << ";;;" << '\n';
            }
            else {
                int tiempo = 0;
                for (int v = i; v != origen; v = PB[v]) {
                    tiempo += coste(PB[v], v);
                }
                int tramos = 0;
                for (int v = i; v != origen; v = P[v]) {
                    tramos++;
                }
                cout << B[i] << ";" << tiempo << ";" << tramos << ";" << D[i] << '\n';
            }
        }
    }
}

// FLOYD: comprueba las distancias de Dijkstra en todo el grafo estático.
void Grafo::comprobarFloyd() {
    int n = numElem();
    vector<vector<int> > D(n, vector<int>(n, INFINITO));
    for (int i = 0; i < n; i++) {
        list<Arco>::iterator it = lista[i].begin();
        while (it != lista[i].end()) {
            D[i][it->destino] = it->coste;
            it++;
        }
        D[i][i] = 0;
    }
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < n; i++) {
            if (D[i][k] != INFINITO) {
                for (int j = 0; j < n; j++) {
                    if (D[i][k] + D[k][j] < D[i][j]) {
                        D[i][j] = D[i][k] + D[k][j];
                    }
                }
            }
        }
    }

    int errores = 0;
    vector<int> distancia, anterior;
    for (int i = 0; i < n; i++) {
        dijkstra(i, distancia, anterior);
        for (int j = 0; j < n; j++) {
            if (D[i][j] != distancia[j]) {
                errores++;
            }
        }
    }
    cout << "Floyd y Dijkstra: " << n * n << " pares, " << errores << " diferencias" << '\n';
}
