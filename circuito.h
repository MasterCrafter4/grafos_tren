#ifndef CIRCUITO_H
#define CIRCUITO_H

#include "horario.h"

enum Estrategia { BPA, DIJKSTRA, CSA };

// Cada etapa termina en una visita, salvo la última, que vuelve a Murcia.
struct Resultado {
    std::vector<std::string> ciudades;
    std::vector<std::list<int> > etapas;
    int tramos = 0, trenes = 0, transbordos = 0;
    int movimiento = 0, espera = 0, estancia = 0, regreso = -1;
    double ejecucion = 0;    // Milisegundos.
};

// CLASE: organiza las visitas y mide el recorrido con el horario ya cargado.
class Circuito {
private:
    Horario& horario;

    int seleccionar(Estrategia estrategia, int actual, int estancia,
                    const std::vector<int>& opciones, const std::vector<bool>& visitada,
                    const std::vector<int>& distancia);
    void construir(Estrategia estrategia, int estancia, int margen, Resultado& resultado);
    void medir(Resultado& resultado, int estancia);
    void mostrarFila(const Resultado& resultado, Estrategia estrategia);

public:
    explicit Circuito(Horario& horario);
    Resultado ejecutar(Estrategia estrategia, int horas, int margen);
    void mostrarCircuito(const Resultado& resultado, Estrategia estrategia, int horas, int margen);
    void comparar(int horas, int margen);
};

#endif
