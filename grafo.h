#ifndef GRAFO_H
#define GRAFO_H

#include <list>
#include <vector>
#include "estacion.h"

// CLASE: representa un sucesor y el coste del arco.
class Arco {
    friend class Grafo;
private:
    int destino;
    int coste;

public:
    Arco(int nuevoDestino, int nuevoCoste);
};

// CLASE: gestiona las listas de adyacencia del grafo dirigido.
class Grafo {
private:
    std::vector<Estacion> estaciones;
    std::vector<std::list<Arco> > lista;
    int murcia;
    int contador;

public:
    Grafo();
    bool leer(std::string fichero);
    void insertar(int origen, int destino, int duracion);
    int numElem();
    int getMurcia();
    Estacion& estacion(int id);
    void candidatas();
    void resumen();

    // D guarda la distancia y P un único predecesor por estación.
    void bpa(int origen, std::vector<int>& D, std::vector<int>& P);
    void dijkstra(int origen, std::vector<int>& D, std::vector<int>& P);
};

#endif
