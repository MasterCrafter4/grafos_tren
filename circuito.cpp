#include "circuito.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

const char* const nombres[] = {"BPA", "Dijkstra", "CSA"};

Circuito::Circuito(Horario& datos) : horario(datos) {
}

// Las opciones son horas de llegada, respetando el camino de cada estrategia.
int Circuito::seleccionar(Estrategia estrategia, int actual, int estancia,
                         const vector<int>& opciones, const vector<bool>& visitada,
                         const vector<int>& distancia) {
    Grafo& red = horario.getGrafo();
    int mejor = -1;
    int prioridadMejor = 0, llegadaMejor = 0;
    for (int i = 0; i < red.numElem(); i++) {
        if (opciones[i] == -1 || visitada[i] || i == actual ||
            red.estacion(i).getCiudad().empty()) {
            continue;
        }
        int llegada = opciones[i];
        if (llegada + estancia >= horario.limite()) {
            continue;
        }

        int prioridad = estrategia == CSA ? llegada : distancia[i];

        // Si también coincide la llegada, se conserva el menor id por orden de recorrido.
        if (mejor == -1 || prioridad < prioridadMejor ||
            (prioridad == prioridadMejor && llegada < llegadaMejor)) {
            mejor = i;
            prioridadMejor = prioridad;
            llegadaMejor = llegada;
        }
    }
    return mejor;
}

void Circuito::construir(Estrategia estrategia, int estancia, int margen, Resultado& resultado) {
    Grafo& red = horario.getGrafo();
    int murcia = red.getMurcia();
    int actual = murcia;
    int inicio = 0;
    vector<bool> visitada(red.numElem(), false);
    list<int> vuelta;
    vector<int> opciones, distancia, P;

    while (inicio < horario.limite()) {
        // Un árbol de caminos mínimos desde la estación actual. En CSA, P queda vacío.
        if (estrategia == BPA) {
            red.bpa(actual, distancia, P);
        }
        else if (estrategia == DIJKSTRA) {
            red.dijkstra(actual, distancia, P);
        }

        // Un solo barrido verifica los caminos desde la estación actual.
        horario.buscarDesde(actual, inicio, margen, P, opciones);

        int elegido = -1;
        int salida = 0;
        while (elegido == -1) {
            int v = seleccionar(estrategia, actual, estancia, opciones, visitada, distancia);
            if (v == -1) {
                break;
            }
            salida = opciones[v] + estancia;
            // El regreso siempre usa CSA, sea cual sea la estrategia de ida.
            if (horario.buscarCamino(v, murcia, salida, margen, vuelta)) {
                elegido = v;
            }
            else {
                // Solo se descarta esta estación para la etapa actual.
                opciones[v] = -1;
            }
        }
        if (elegido == -1) {
            break;
        }

        resultado.etapas.push_back(list<int>());
        horario.reconstruir(elegido, resultado.etapas.back());
        string ciudad = red.estacion(elegido).getCiudad();
        resultado.ciudades.push_back(ciudad);
        for (int i = 0; i < red.numElem(); i++) {
            if (red.estacion(i).getCiudad() == ciudad) {
                visitada[i] = true;
            }
        }
        actual = elegido;
        inicio = salida;
    }

    // Al agotarse las opciones queda guardada la última vuelta válida.
    if (!vuelta.empty()) {
        resultado.etapas.push_back(vuelta);
    }
}

// El reloj empieza a las 00:00 del primer día. Reservamos exactamente la
// estancia mínima. El exceso hasta el siguiente tren se contabiliza como espera.
void Circuito::medir(Resultado& resultado, int estancia) {
    int disponible = 0;
    for (size_t i = 0; i < resultado.etapas.size(); i++) {
        const list<int>& camino = resultado.etapas[i];
        int anterior = -1;
        for (list<int>::const_iterator it = camino.begin(); it != camino.end(); it++) {
            int salida = horario.getSalida(*it);
            int llegada = horario.getLlegada(*it);
            resultado.tramos++;
            resultado.movimiento += llegada - salida;
            // Incluye la espera inicial, los cambios y las paradas a bordo.
            resultado.espera += salida - disponible;
            if (anterior == -1 || horario.getAnterior(*it) != anterior) {
                resultado.trenes++;
                if (anterior != -1) {
                    resultado.transbordos++;
                }
            }
            anterior = *it;
            disponible = llegada;
        }
        if (i < resultado.ciudades.size()) {
            resultado.estancia += estancia;
            disponible += estancia;
        }
        else {
            resultado.regreso = disponible;
        }
    }
}

// La carga y la impresión quedan fuera del cronómetro.
Resultado Circuito::ejecutar(Estrategia estrategia, int horas, int margen) {
    Resultado resultado;
    chrono::steady_clock::time_point inicio = chrono::steady_clock::now();
    construir(estrategia, horas * 3600, margen, resultado);
    medir(resultado, horas * 3600);
    resultado.ejecucion = chrono::duration<double, milli>(chrono::steady_clock::now() - inicio).count();
    return resultado;
}

// Las horas acumuladas pueden superar las 24.
static string duracion(int segundos) {
    ostringstream texto;
    texto << segundos / 3600 << ":" << setfill('0') << setw(2) << segundos / 60 % 60
          << ":" << setw(2) << segundos % 60;
    return texto.str();
}

static void cabecera(int horas, int margen) {
    cout << "Estancia mínima: " << horas << " h. Margen general: " << margen / 60 << " min\n";
}

static void columnas() {
    cout << "Criterio  Visitas  Tramos  Trenes  Transb.  Movimiento    Espera  Estancia"
         << "      Regreso a Murcia   Ejec. ms\n";
}

static void aclaraciones() {
    cout << "Duraciones en h:mm:ss. Transb. = transbordos dentro de cada etapa.\n"
         << "La espera incluye la inicial, las paradas a bordo, los enlaces y el tiempo extra tras cada estancia.\n";
}

void Circuito::mostrarFila(const Resultado& r, Estrategia estrategia) {
    ostringstream fila;
    fila << left << setw(10) << nombres[estrategia] << right << setw(7) << r.ciudades.size()
         << setw(8) << r.tramos << setw(8) << r.trenes << setw(9) << r.transbordos
         << setw(12) << duracion(r.movimiento) << setw(10) << duracion(r.espera)
         << setw(10) << duracion(r.estancia) << setw(22)
         << (r.regreso == -1 ? "Sin circuito" : horario.fecha(r.regreso))
         << fixed << setprecision(3) << setw(11) << r.ejecucion;
    cout << fila.str() << '\n';
}

void Circuito::mostrarCircuito(const Resultado& r, Estrategia estrategia, int horas, int margen) {
    cabecera(horas, margen);
    for (size_t i = 0; i < r.ciudades.size(); i++) {
        cout << "Visita " << i + 1 << ". " << r.ciudades[i] << '\n';
        horario.mostrar(r.etapas[i]);
        int llegada = horario.getLlegada(r.etapas[i].back());
        cout << "  Disponible desde " << horario.fecha(llegada + horas * 3600) << '\n';
    }
    if (r.ciudades.empty()) {
        cout << "Sin circuito en el intervalo\n";
    }
    else {
        cout << "Regreso a Murcia\n";
        horario.mostrar(r.etapas.back());
        cout << "Total: " << r.ciudades.size() << (r.ciudades.size() == 1 ? " ciudad." : " ciudades.")
             << " Llegada a Murcia: " << horario.fecha(r.regreso) << '\n';
    }
    columnas();
    mostrarFila(r, estrategia);
    aclaraciones();
}

void Circuito::comparar(int horas, int margen) {
    const Estrategia estrategias[] = {BPA, DIJKSTRA, CSA};
    const int total = sizeof(estrategias) / sizeof(estrategias[0]);
    Resultado resultados[total];
    for (int i = 0; i < total; i++) {
        resultados[i] = ejecutar(estrategias[i], horas, margen);
    }
    cabecera(horas, margen);
    columnas();
    for (int i = 0; i < total; i++) {
        mostrarFila(resultados[i], estrategias[i]);
    }
    aclaraciones();
    for (int i = 0; i < total; i++) {
        cout << nombres[estrategias[i]] << ": ";
        if (resultados[i].ciudades.empty()) {
            cout << "Sin circuito\n";
        }
        else {
            cout << "Murcia";
            for (size_t j = 0; j < resultados[i].ciudades.size(); j++) {
                cout << " -> " << resultados[i].ciudades[j];
            }
            cout << " -> Murcia\n";
        }
    }
}
