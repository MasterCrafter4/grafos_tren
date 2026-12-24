#ifndef ESTACION_H
#define ESTACION_H

#include <string>

// CLASE: representa una estación de la red ferroviaria.
class Estacion {
private:
    int identificador;
    std::string codigo;
    std::string nombre;
    std::string ciudad;
    bool murcia;

public:
    Estacion();
    bool leer(std::string linea, int posicion);
    void mostrar();
    std::string getNombre();
    std::string getCiudad();
    bool esMurcia();
};

#endif
