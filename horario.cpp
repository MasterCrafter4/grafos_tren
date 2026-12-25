#include "horario.h"
#include <iostream>
#include <sstream>
#include <iomanip>

using namespace std;

// Devuelve el tramo del que se puede bajar para tomar este tren.
int Horario::cambiar(Tramo& t, int margen) {
    int v = t.origen;
    list<int>::iterator it = llegadas[v].begin();
    while (it != llegadas[v].end()) {
        Tramo& a = tramos[*it];
        int minimo = margen;
        list<Transbordo>::iterator r = reglas[v].begin();
        while (r != reglas[v].end()) {
            if (r->origen == v &&
                (r->rutaDe.empty() || viajes[a.viaje].ruta == r->rutaDe) &&
                (r->rutaA.empty() || viajes[t.viaje].ruta == r->rutaA)) {
                minimo = r->minimo;
            }
            r++;
        }
        if (t.salida - a.llegada >= minimo) {
            return *it;
        }
        it++;
    }

    // Cambiar de estación solo está permitido por una regla explícita.
    list<Transbordo>::iterator r = reglas[v].begin();
    while (r != reglas[v].end()) {
        int pos = ultimo[r->origen];
        if (r->origen != v && pos != -1 &&
            t.salida - tramos[pos].llegada >= r->minimo) {
            return pos;
        }
        r++;
    }
    return -2;
}

// Conserva la primera llegada. Si el cambio depende de la ruta,
// hay que conservar una primera llegada por cada ruta de entrada.
void Horario::anotar(int pos) {
    Tramo& t = tramos[pos];
    int v = t.destino;
    if (ultimo[v] == -1 || t.llegada < tramos[ultimo[v]].llegada) {
        ultimo[v] = pos;
    }

    list<int>::iterator it = llegadas[v].begin();
    if (!reglas[v].empty()) {
        while (it != llegadas[v].end() &&
               viajes[tramos[*it].viaje].ruta != viajes[t.viaje].ruta) {
            it++;
        }
    }
    if (it == llegadas[v].end()) {
        llegadas[v].push_back(pos);
    }
    else if (t.llegada < tramos[*it].llegada) {
        *it = pos;
    }
}

// Recorre los tramos ordenados por salida.
// padre vale -2 si no se puede tomar el tramo y -1 si inicia el camino.
void Horario::calcular(int origen, int inicio, int margen, int destino) {
    ultimo.assign(red.numElem(), -1);
    llegadas.clear();
    llegadas.resize(red.numElem());
    padre.assign(tramos.size(), -2);

    for (int i = 0; i < (int) tramos.size(); i++) {
        Tramo& t = tramos[i];
        if (t.salida < inicio) {
            continue;
        }
        if (destino != -1 && ultimo[destino] != -1 &&
            t.salida >= tramos[ultimo[destino]].llegada) {
            break;
        }

        // Si podemos subir en el origen, el recorrido empieza aquí.
        if (t.origen == origen && t.subir) {
            padre[i] = -1;
        }
        else if (t.anterior != -1 && padre[t.anterior] != -2) {
            padre[i] = t.anterior;
        }
        else if (t.subir) {
            padre[i] = cambiar(t, margen);
        }
        if (padre[i] != -2 && t.bajar) {
            anotar(i);
        }
    }
}

void Horario::reconstruir(int destino, list<int>& camino) {
    camino.clear();
    int pos = ultimo[destino];
    while (pos != -1) {
        camino.push_front(pos);
        pos = padre[pos];
    }
}

string Horario::fecha(int tiempo) {
    ostringstream salida;
    salida << dias[tiempo / 86400] << " " << setfill('0')
           << setw(2) << tiempo / 3600 % 24 << ":"
           << setw(2) << tiempo / 60 % 60 << ":" << setw(2) << tiempo % 60;
    return salida.str();
}

// Agrupa las paradas consecutivas de un mismo tren.
void Horario::mostrar(list<int>& camino) {
    list<int>::iterator it = camino.begin();
    int anterior = -1;
    int trenes = 0;
    while (it != camino.end()) {
        int primero = *it;
        int fin = primero;
        Tramo& t = tramos[primero];
        if (anterior != -1 && tramos[anterior].destino != t.origen) {
            cout << "  Cambio de estación por enlace autorizado" << '\n';
        }
        it++;
        while (it != camino.end() && tramos[*it].anterior == fin) {
            fin = *it;
            it++;
        }
        Viaje& v = viajes[t.viaje];
        cout << "  " << fecha(t.salida) << "  " << red.estacion(t.origen).getNombre()
             << " -> " << fecha(tramos[fin].llegada) << "  "
             << red.estacion(tramos[fin].destino).getNombre()
             << "  [" << v.red << " " << v.linea << ", viaje " << t.viaje << "]" << '\n';
        trenes++;
        anterior = fin;
    }
    if (trenes > 0) {
        cout << "  " << camino.size() << (camino.size() == 1 ? " tramo, " : " tramos, ")
             << trenes << (trenes == 1 ? " tren, " : " trenes, ")
             << trenes - 1 << (trenes == 2 ? " transbordo" : " transbordos") << '\n';
    }
}

void Horario::ruta(int origen, int destino, int inicio, int margen) {
    if (origen == destino) {
        cout << "Ya estás en el destino. 0 tramos" << '\n';
        return;
    }
    calcular(origen, inicio, margen, destino);
    if (ultimo[destino] == -1) {
        cout << "Sin ruta en el intervalo" << '\n';
        return;
    }

    list<int> camino;
    reconstruir(destino, camino);
    mostrar(camino);
    cout << "Segundos desde la hora solicitada: "
         << tramos[ultimo[destino]].llegada - inicio << '\n';
}

// Elige la ciudad nueva a la que se puede llegar antes.
// Antes de aceptar la visita comprueba que se puede volver a Murcia.
void Horario::circuito(int horas, int margen) {
    int murcia = red.getMurcia();
    int actual = murcia;
    int inicio = 0;
    int visitas = 0;
    vector<bool> visitada(red.numElem(), false);
    list<int> ida, vuelta;
    vector<int> opciones, padreIda;
    cout << "Estancia mínima: " << horas << " h. Margen general: "
         << margen / 60 << " min" << '\n';

    while (inicio < limite()) {
        calcular(actual, inicio, margen, -1);
        opciones.swap(ultimo);
        padreIda.swap(padre);
        int elegido = -1;
        int salida = 0;

        // Una estación sin regreso no descarta otras de su ciudad.
        while (elegido == -1) {
            int mejor = limite();
            int v = -1;
            for (int i = 0; i < red.numElem(); i++) {
                if (opciones[i] != -1 && !visitada[i] && i != actual &&
                    !red.estacion(i).getCiudad().empty() &&
                    tramos[opciones[i]].llegada < mejor) {
                    mejor = tramos[opciones[i]].llegada;
                    v = i;
                }
            }
            if (v == -1 || mejor + horas * 3600 >= limite()) {
                break;
            }

            salida = mejor + horas * 3600;
            calcular(v, salida, margen, murcia);
            if (ultimo[murcia] != -1) {
                elegido = v;
                reconstruir(murcia, vuelta);
            }
            else {
                opciones[v] = -1;
            }
        }

        if (elegido == -1) {
            break;
        }
        ultimo.swap(opciones);
        padre.swap(padreIda);
        reconstruir(elegido, ida);
        string ciudad = red.estacion(elegido).getCiudad();
        visitas++;
        cout << "Visita " << visitas << ". " << ciudad << '\n';
        mostrar(ida);
        cout << "  Disponible desde " << fecha(salida) << '\n';
        for (int i = 0; i < red.numElem(); i++) {
            if (red.estacion(i).getCiudad() == ciudad) {
                visitada[i] = true;
            }
        }
        actual = elegido;
        inicio = salida;
    }
    if (visitas == 0) {
        cout << "Sin circuito en el intervalo" << '\n';
        return;
    }
    cout << "Regreso a Murcia" << '\n';
    mostrar(vuelta);
    cout << "Total: " << visitas << (visitas == 1 ? " ciudad." : " ciudades.") << " Llegada a Murcia: "
         << fecha(tramos[vuelta.back()].llegada) << '\n';
}
