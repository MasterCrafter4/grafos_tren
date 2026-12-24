#include "estacion.h"
#include <iostream>
#include <sstream>

using namespace std;

Estacion::Estacion() {
    identificador = -1;
    murcia = false;
}

// Lee la estación y conserva los ceros iniciales del código.
bool Estacion::leer(string linea, int posicion) {
    istringstream entrada(linea);
    string campo;
    char separador;
    if (!(entrada >> identificador >> separador) || separador != ';' ||
        identificador != posicion) {
        return false;
    }
    getline(entrada, codigo, ';');
    getline(entrada, nombre, ';');

    // Salta las coordenadas, el municipio, la provincia y el país.
    for (int i = 0; i < 5; i++) {
        getline(entrada, campo, ';');
    }
    getline(entrada, ciudad, ';');
    getline(entrada, campo);
    murcia = campo == "1";
    return !codigo.empty() && !nombre.empty() && (murcia || campo == "0");
}

void Estacion::mostrar() {
    cout << identificador << ". " << nombre << " (" << codigo << ")";
    if (!ciudad.empty()) {
        cout << " - " << ciudad;
    }
    cout << '\n';
}

string Estacion::getNombre() {
    return nombre;
}

string Estacion::getCiudad() {
    return ciudad;
}

bool Estacion::esMurcia() {
    return murcia;
}
