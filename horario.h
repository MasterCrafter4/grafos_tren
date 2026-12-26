#ifndef HORARIO_H
#define HORARIO_H

#include "grafo.h"

// CLASE: guarda un tramo entre dos paradas consecutivas.
class Tramo {
    friend class Horario;
private:
    int origen, destino, salida, llegada;
    int viaje, secuencia, anterior;
    bool subir, bajar;
};

// CLASE: identifica una circulación en una fecha concreta.
class Viaje {
    friend class Horario;
private:
    std::string ruta, linea, red;
};

// CLASE: almacena el tiempo mínimo de un cambio de tren.
class Transbordo {
    friend class Horario;
private:
    int origen, minimo;
    std::string rutaDe, rutaA;
};

// CLASE: calcula los recorridos que permiten los horarios.
class Horario {
private:
    Grafo red;
    std::vector<Viaje> viajes;
    std::vector<Tramo> tramos;
    std::vector<std::list<Transbordo> > reglas;
    std::vector<std::string> dias;

    // LECTURA DE LOS DATOS.
    bool leerViajes(std::string fichero);
    bool leerTramos(std::string fichero);
    bool leerCambios(std::string fichero);

    // CAMINOS CON HORARIOS.
    std::vector<int> ultimo, padre;
    std::vector<int> ultimoIda, padreIda;
    std::vector<std::list<int> > llegadas;
    int cambiar(Tramo& t, int margen, bool permitirEnlace);
    void anotar(int pos);
    void calcular(int origen, int inicio, int margen, int destino, const std::vector<int>& P);

public:
    bool leer(std::string carpeta);
    Grafo& getGrafo();
    int limite();
    void resumen();

    // Guarda los caminos desde el origen. Una hora de -1 indica que no se llega.
    void buscarDesde(int origen, int inicio, int margen, const std::vector<int>& P,
                     std::vector<int>& horas);
    // Recupera la ida calculada en la última llamada a buscarDesde.
    void reconstruir(int destino, std::list<int>& camino);
    // Busca un camino libre sin perder el resultado de buscarDesde.
    bool buscarCamino(int origen, int destino, int inicio, int margen, std::list<int>& camino);

    int getSalida(int tramo);
    int getLlegada(int tramo);
    int getAnterior(int tramo);
    void mostrar(const std::list<int>& camino);
    std::string fecha(int tiempo);
};

#endif
