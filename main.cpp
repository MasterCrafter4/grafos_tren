#include <iostream>
#include "interprete.h"

using namespace std;

int main(int argc, char* argv[]) {
    Horario horario;
    string carpeta = "datos_grafo";
    if (argc == 2) {
        carpeta = argv[1];
    }
    if (argc > 2 || !horario.leer(carpeta)) {
        cerr << "No se pudieron cargar los datos de " << carpeta << '\n';
        return 1;
    }

    interpretar(horario);
    return 0;
}
