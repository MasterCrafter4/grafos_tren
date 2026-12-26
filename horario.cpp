#include "horario.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cstdio>

using namespace std;

// Lee una fila de los CSV generados por limpiar_grafos.py.
static bool separar(string linea, string campos[], int n) {
    if (!linea.empty() && linea.back() == '\r') {
        linea.pop_back();
    }
    istringstream entrada(linea);
    for (int i = 0; i < n; i++) {
        if (!getline(entrada, campos[i], ';')) {
            return false;
        }
    }
    return entrada.eof();
}

bool Horario::leerViajes(string fichero) {
    ifstream entrada(fichero);
    string linea, campos[7];
    getline(entrada, linea);

    while (getline(entrada, linea)) {
        if (!separar(linea, campos, 7) || campos[0] != to_string(viajes.size()) ||
            campos[6] != "2") {
            return false;
        }
        Viaje nuevo;
        nuevo.red = campos[1];
        nuevo.ruta = campos[4];
        nuevo.linea = campos[5];
        viajes.push_back(nuevo);
    }
    return entrada.eof() && !viajes.empty();
}

// Las reglas de este lote son de tipo 2 y no dependen del trip_id.
bool Horario::leerCambios(string fichero) {
    ifstream entrada(fichero);
    string linea, campos[8];
    getline(entrada, linea);
    reglas.resize(red.numElem());

    while (getline(entrada, linea)) {
        Transbordo nuevo;
        int destino;
        if (!separar(linea, campos, 8) || campos[6] != "2" ||
            !campos[4].empty() || !campos[5].empty() ||
            !(istringstream(campos[0]) >> nuevo.origen) ||
            !(istringstream(campos[1]) >> destino) ||
            !(istringstream(campos[7]) >> nuevo.minimo) ||
            nuevo.origen < 0 || nuevo.origen >= red.numElem() ||
            destino < 0 || destino >= red.numElem() || nuevo.minimo <= 0) {
            return false;
        }
        nuevo.rutaDe = campos[2];
        nuevo.rutaA = campos[3];
        if (nuevo.origen != destino && (!nuevo.rutaDe.empty() || !nuevo.rutaA.empty())) {
            return false;
        }
        reglas[destino].push_back(nuevo);
    }
    return entrada.eof();
}

// Guarda cada horario y añade la conexión al grafo sin horarios.
bool Horario::leerTramos(string fichero) {
    ifstream entrada(fichero);
    string linea;
    getline(entrada, linea);
    vector<int> anterior(viajes.size(), -1);
    int salida = 0;

    while (getline(entrada, linea)) {
        Tramo t;
        int duracion, subir, bajar;
        char sobra;
        int leidos = sscanf(linea.c_str(), "%d;%d;%d;%d;%d;%d;%d;%d;%d %c",
                            &t.origen, &t.destino, &t.salida, &t.llegada, &duracion,
                            &t.viaje, &t.secuencia, &subir, &bajar, &sobra);
        if (leidos != 9 || t.origen < 0 || t.origen >= red.numElem() ||
            t.destino < 0 || t.destino >= red.numElem() ||
            t.viaje < 0 || t.viaje >= (int) viajes.size() ||
            t.salida < salida || t.llegada < t.salida || t.llegada >= limite() ||
            duracion != t.llegada - t.salida || subir < 0 || subir > 1 ||
            bajar < 0 || bajar > 1) {
            return false;
        }
        salida = t.salida;
        t.subir = subir;
        t.bajar = bajar;

        // El siguiente número de secuencia puede saltarse posiciones.
        t.anterior = anterior[t.viaje];
        if (t.anterior != -1) {
            Tramo& a = tramos[t.anterior];
            if (a.destino != t.origen || a.llegada > t.salida ||
                a.secuencia >= t.secuencia) {
                return false;
            }
        }
        anterior[t.viaje] = tramos.size();
        tramos.push_back(t);
        red.insertar(t.origen, t.destino, duracion);
    }
    return entrada.eof() && !tramos.empty();
}

bool Horario::leer(string carpeta) {
    carpeta += "/";
    ifstream entrada(carpeta + "resumen.csv");
    string linea, campos[5];
    getline(entrada, linea);
    int total = 0;
    while (getline(entrada, linea)) {
        int n, c;
        if (!separar(linea, campos, 5) || !(istringstream(campos[1]) >> n) ||
            !(istringstream(campos[2]) >> c) || n < 0 || c < 0) {
            return false;
        }
        dias.push_back(campos[0]);
        total += n + c;
    }
    if (dias.empty() || !red.leer(carpeta + "vertices.csv") ||
        !leerViajes(carpeta + "viajes.csv") || !leerCambios(carpeta + "transbordos.csv")) {
        cerr << "Revisa resumen, vertices, viajes y transbordos." << '\n';
        return false;
    }
    tramos.reserve(total);
    if (!leerTramos(carpeta + "aristas.csv") || (int) tramos.size() != total) {
        cerr << "Revisa aristas.csv tras " << tramos.size() << " filas." << '\n';
        return false;
    }

    return true;
}

Grafo& Horario::getGrafo() {
    return red;
}

int Horario::limite() {
    return dias.size() * 86400;
}

int Horario::getSalida(int tramo) {
    return tramos[tramo].salida;
}

int Horario::getLlegada(int tramo) {
    return tramos[tramo].llegada;
}

int Horario::getAnterior(int tramo) {
    return tramos[tramo].anterior;
}

void Horario::resumen() {
    red.resumen();
    cout << "Periodo: " << dias.front() << " a " << dias.back() << " (" << dias.size()
         << (dias.size() == 1 ? " día)\n" : " días)\n");
    cout << viajes.size() << " circulaciones y " << tramos.size() << " tramos con horario\n";
}

// Devuelve el tramo del que se puede bajar para tomar este tren.
int Horario::cambiar(Tramo& t, int margen, bool permitirEnlace) {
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

    // Los enlaces entre estaciones no son arcos ferroviarios del camino fijado.
    if (!permitirEnlace) {
        return -2;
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
// P vacío permite cualquier camino. En otro caso, P fija la entrada a cada estación.
void Horario::calcular(int origen, int inicio, int margen, int destino, const vector<int>& P) {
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

        // Se comprueba cada tramo, incluso si seguimos a bordo del mismo tren.
        // Al encadenar estos arcos solo se puede recorrer el camino mínimo de P.
        if (!P.empty() && P[t.destino] != t.origen) {
            continue;
        }

        // Si podemos subir en el origen, el recorrido empieza aquí.
        if (t.origen == origen && t.subir) {
            padre[i] = -1;
        }
        else if (t.anterior != -1 && padre[t.anterior] != -2) {
            padre[i] = t.anterior;
        }
        else if (t.subir) {
            padre[i] = cambiar(t, margen, P.empty());
        }
        if (padre[i] != -2 && t.bajar) {
            anotar(i);
        }
    }
}

void Horario::buscarDesde(int origen, int inicio, int margen, const vector<int>& P,
                          vector<int>& horas) {
    calcular(origen, inicio, margen, -1, P);
    // Las consultas de regreso pueden reutilizar ultimo y padre sin borrar la ida.
    ultimoIda.swap(ultimo);
    padreIda.swap(padre);
    horas.resize(red.numElem());
    for (int i = 0; i < red.numElem(); i++) {
        horas[i] = ultimoIda[i] == -1 ? -1 : tramos[ultimoIda[i]].llegada;
    }
}

static void formarCamino(int pos, const vector<int>& padre, list<int>& camino) {
    camino.clear();
    while (pos != -1) {
        camino.push_front(pos);
        pos = padre[pos];
    }
}

void Horario::reconstruir(int destino, list<int>& camino) {
    if (ultimoIda.empty()) {
        camino.clear();
        return;
    }
    formarCamino(ultimoIda[destino], padreIda, camino);
}

bool Horario::buscarCamino(int origen, int destino, int inicio, int margen, list<int>& camino) {
    const vector<int> libre;
    calcular(origen, inicio, margen, destino, libre);
    if (ultimo[destino] == -1) {
        // Si falla la consulta se conserva el último regreso válido.
        return false;
    }
    formarCamino(ultimo[destino], padre, camino);
    return true;
}

string Horario::fecha(int tiempo) {
    ostringstream salida;
    salida << dias[tiempo / 86400] << " " << setfill('0')
           << setw(2) << tiempo / 3600 % 24 << ":"
           << setw(2) << tiempo / 60 % 60 << ":" << setw(2) << tiempo % 60;
    return salida.str();
}

// Agrupa las paradas consecutivas de un mismo tren.
void Horario::mostrar(const list<int>& camino) {
    list<int>::const_iterator it = camino.begin();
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
