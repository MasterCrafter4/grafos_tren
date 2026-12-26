#include "interprete.h"
#include "circuito.h"
#include <iostream>
#include <sstream>

using namespace std;

static void menu() {
    cout << "resumen\ncandidatas\n"
         << "circuito bpa horas margen\ncircuito dijkstra horas margen\n"
         << "circuito csa horas margen\n"
         << "comparar horas margen\nsalir\n";
}

static bool leerEstrategia(istringstream& entrada, Estrategia& estrategia) {
    string nombre;
    entrada >> nombre;
    if (nombre == "bpa") {
        estrategia = BPA;
    }
    else if (nombre == "dijkstra") {
        estrategia = DIJKSTRA;
    }
    else if (nombre == "csa") {
        estrategia = CSA;
    }
    else {
        return false;
    }
    return true;
}

static void procesar_circuito(string comando, istringstream& entrada, Horario& horario) {
    Estrategia estrategia = CSA;
    int horas, margen;
    string sobra;
    if ((comando == "circuito" && !leerEstrategia(entrada, estrategia)) ||
        !(entrada >> horas >> margen) || entrada >> sobra ||
        horas < 1 || horas > horario.limite() / 3600 || margen < 1 || margen > 60) {
        if (comando == "circuito") {
            cout << "Uso: circuito bpa|dijkstra|csa horas margen\n";
        }
        else {
            cout << "Uso: comparar horas margen\n";
        }
        return;
    }

    Circuito circuito(horario);
    margen *= 60;
    if (comando == "comparar") {
        circuito.comparar(horas, margen);
    }
    else {
        Resultado resultado = circuito.ejecutar(estrategia, horas, margen);
        circuito.mostrarCircuito(resultado, estrategia, horas, margen);
    }
}

void interpretar(Horario& horario) {
    Grafo& grafo = horario.getGrafo();
    string linea, comando, sobra;
    menu();
    while (getline(cin, linea)) {
        istringstream entrada(linea);
        if (!(entrada >> comando)) {
            continue;
        }
        if (comando == "circuito" || comando == "comparar") {
            procesar_circuito(comando, entrada, horario);
        }
        else if (entrada >> sobra) {
            menu();
        }
        else if (comando == "salir") {
            break;
        }
        else if (comando == "resumen") {
            horario.resumen();
        }
        else if (comando == "candidatas") {
            grafo.candidatas();
        }
        else {
            menu();
        }
    }
}
