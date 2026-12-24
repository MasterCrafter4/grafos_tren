#include <iostream>
#include <sstream>
#include "horario.h"

using namespace std;

bool valido(Grafo& grafo, int id) {
    return id >= 0 && id < grafo.numElem();
}

void procesar_camino(string comando, istringstream& entrada, Grafo& grafo) {
    int origen, destino;
    if (entrada >> origen >> destino && valido(grafo, origen) && valido(grafo, destino)) {
        grafo.camino(origen, destino, comando == "bpa");
    }
    else {
        cout << "Revisa los identificadores" << '\n';
    }
}

void procesar_ruta(istringstream& entrada, Horario& horario) {
    int origen, destino, dia, hora, minuto, margen;
    Grafo& grafo = horario.getGrafo();

    if (entrada >> origen >> destino >> dia >> hora >> minuto >> margen &&
        valido(grafo, origen) && valido(grafo, destino) &&
        dia >= 1 && dia <= horario.limite() / 86400 &&
        hora >= 0 && hora < 24 && minuto >= 0 && minuto < 60 &&
        margen >= 1 && margen <= 60) {
        int inicio = (dia - 1) * 86400 + hora * 3600 + minuto * 60;
        horario.ruta(origen, destino, inicio, margen * 60);
    }
    else {
        cout << "Uso: ruta origen destino dia hora minuto margen" << '\n';
    }
}

void procesar_circuito(istringstream& entrada, Horario& horario) {
    int horas, margen;
    if (entrada >> horas >> margen && horas >= 1 && horas <= horario.limite() / 3600 &&
        margen >= 1 && margen <= 60) {
        horario.circuito(horas, margen * 60);
    }
    else {
        cout << "Uso: circuito horas_de_visita margen_en_minutos" << '\n';
    }
}

void Interprete(string comando, istringstream& entrada, Horario& horario) {
    Grafo& grafo = horario.getGrafo();
    int id;
    if (comando == "resumen") {
        grafo.resumen(grafo.getMurcia());
    }
    else if (comando == "candidatas") {
        grafo.candidatas();
    }
    else if (comando == "bpa" || comando == "dijkstra") {
        procesar_camino(comando, entrada, grafo);
    }
    else if (comando == "floyd") {
        grafo.comprobarFloyd();
    }
    else if (comando == "ruta") {
        procesar_ruta(entrada, horario);
    }
    else if (comando == "circuito") {
        procesar_circuito(entrada, horario);
    }
    else if (comando == "comparar") {
        grafo.comparar(grafo.getMurcia());
    }
    else if (comando == "estacion" || comando == "sucesores" || comando == "bpp") {
        if (!(entrada >> id) || !valido(grafo, id)) {
            cout << "Identificador incorrecto" << '\n';
        }
        else if (comando == "estacion") {
            grafo.estacion(id).mostrar();
        }
        else if (comando == "sucesores") {
            grafo.sucesores(id);
        }
        else {
            grafo.resumen(id);
        }
    }
    else {
        cout << "resumen | candidatas | estacion id | sucesores id | bpp id" << '\n'
             << "bpa origen destino | dijkstra origen destino | floyd | comparar" << '\n'
             << "ruta origen destino dia hora minuto margen | circuito horas margen | salir" << '\n';
    }
}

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

    string linea, comando;
    while (getline(cin, linea)) {
        istringstream entrada(linea);
        if (entrada >> comando) {
            if (comando == "salir") {
                break;
            }
            Interprete(comando, entrada, horario);
        }
    }
    return 0;
}
