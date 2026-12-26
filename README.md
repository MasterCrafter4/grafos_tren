# Recorrido por el norte de España en tren desde Murcia

**Algoritmos y Estructuras de Datos I · Tema 4. Grafos · Universidad de Murcia**

Nos propusimos averiguar cuántas ciudades podíamos conocer en tren durante las vacaciones de Navidad, saliendo de Murcia del Carmen el 23 de diciembre de 2026 y regresando a la misma estación como máximo el 6 de enero de 2027. Seleccionamos 22 ciudades y comparamos tres formas de escoger la siguiente visita.

## ¿Por dónde empiezo?

- **Para probar el programa**, sigue los pasos 1, 2 y 4. Los datos ya están preparados en la carpeta `datos_grafo`. Puedes hacer esta parte sin instalar Python.
- **Para obtener también las cinco gráficas**, continúa con el paso 5.
- **Para repetir todo desde los datos originales de Renfe**, sigue los cinco pasos en orden. En el paso 3 volverás a generar los archivos que utilizan tanto el programa como las gráficas.

## 1. Descargar el proyecto

1. [Descarga el proyecto en ZIP](https://github.com/MasterCrafter4/grafos_tren/archive/refs/heads/main.zip). También puedes entrar al [repositorio](https://github.com/MasterCrafter4/grafos_tren), pulsar **Code** y seleccionar **Download ZIP**.
2. Descomprime el archivo. Se creará una carpeta llamada `grafos_tren-main`.
3. Abre esa carpeta. Dentro deben aparecer `Makefile`, `main.cpp`, `visualizar.py`, `limpiar_grafos.py` y la carpeta `datos_grafo`, entre otros archivos.

Si ya utilizas Git, también puedes descargar el proyecto con `git clone https://github.com/MasterCrafter4/grafos_tren.git`. En ese caso la carpeta se llama `grafos_tren`.

## 2. Preparar el equipo y compilar

La terminal es la ventana donde escribiremos las instrucciones para ejecutar el proyecto. Introduce **una orden a la vez**, pulsa Intro y espera a que termine antes de pasar a la siguiente.

### Windows con Visual Studio Code

1. Abre [VS Code](https://code.visualstudio.com/download) y pulsa **Archivo → Abrir carpeta**. Elige la carpeta donde están `main.cpp` y `datos_grafo`.
2. Pulsa **Terminal → Nueva terminal**. Si la terminal no es **PowerShell**, elígela en la flecha junto al botón **+**.
3. En esa terminal, comprueba si tienes el compilador de C++.

```powershell
g++ --version
```

Si aparece la versión, puedes compilar directamente. Si Windows no reconoce `g++`, instala el compilador una sola vez con esta orden. Al terminar, cierra todas las ventanas de VS Code, abre de nuevo el proyecto y vuelve a comprobar la versión.

```powershell
winget install --id BrechtSanders.WinLibs.POSIX.UCRT --exact
```

**Compilar y ejecutar en PowerShell**

Copia las siguientes órdenes en la terminal de VS Code. La primera permite mostrar los acentos, la segunda compila todos los módulos y la última abre el menú.

```powershell
chcp 65001
g++ -std=c++11 -O2 -static main.cpp interprete.cpp estacion.cpp grafo.cpp horario.cpp circuito.cpp -o grafos.exe
.\grafos.exe
```

Cuando aparezca el menú, escribe `comparar 24 15` y pulsa Intro. Para cerrar el programa escribe `salir`. Si vuelves otro día y el código sigue igual, basta con ejecutar `.\grafos.exe`.

**Ya puedes pasar al paso 4 para consultar los comandos.** Si quieres repetir la limpieza o generar las gráficas, escribe primero `salir` y sigue el apartado de Windows del paso 3 o del paso 5.

### macOS y Ubuntu

- **macOS.** En Finder, haz clic derecho sobre la carpeta descomprimida y selecciona **Nueva terminal en la carpeta**. Según tu versión puede estar dentro de **Servicios**.
- **Ubuntu.** Abre la carpeta, haz clic derecho en un espacio vacío y selecciona **Abrir en una terminal**.

#### Comprobar la carpeta

Escribe lo siguiente para ver los archivos de la carpeta actual.

```bash
ls
```

Si ves `Makefile` y `main.cpp`, estás en el lugar correcto. Si solo aparece otra carpeta llamada `grafos_tren-main`, ábrela y vuelve a iniciar la terminal allí.

#### Herramientas necesarias

Utilizamos `g++` para convertir el código en C++ en un programa que pueda ejecutar el equipo. La herramienta `make` lee el archivo `Makefile` y se encarga de compilar los módulos en el orden necesario.

Si ya tienes estas herramientas, pasa directamente a **Compilar**.

**En macOS**, ejecuta esta orden y acepta la instalación que aparecerá en pantalla.

```bash
xcode-select --install
```

**En Ubuntu**, ejecuta estas órdenes. También instalan las herramientas de Python para los pasos 3 y 5. Si se solicita tu contraseña, escríbela y pulsa Intro aunque no aparezcan caracteres en pantalla.

```bash
sudo apt update
sudo apt install build-essential python3 python3-venv python3-pip
```

#### Compilar

```bash
make
```

Al terminar se genera un archivo llamado `a.out`. Este es el programa que vamos a ejecutar. **Si solo quieres probarlo con los datos preparados, pasa al paso 4.**

## 3. Repetir la limpieza de los datos originales (opcional)

Para usar los CSV que acompañan al proyecto puedes saltarte este paso. La limpieza y las gráficas necesitan Python 3.9 o posterior. Comprueba la versión con `py -3 --version` en Windows o `python3 --version` en macOS y Ubuntu. Si falta, instala [Python](https://www.python.org/downloads/) y vuelve a abrir la terminal.

Coloca `Renfe_Originales.zip` junto a `limpiar_grafos.py`. Dentro del ZIP están `estaciones.csv`, `google_transit.zip` y `fomento_transit.zip`. Las tres primeras órdenes extraen esos archivos. La última procesa los horarios y genera los seis CSV en una carpeta nueva llamada `datos_nuevos`, conservando los de `datos_grafo`.

**Windows · PowerShell de VS Code**

```powershell
py -3 -m zipfile -e Renfe_Originales.zip originales
py -3 -m zipfile -e originales/google_transit.zip originales/google_transit
py -3 -m zipfile -e originales/fomento_transit.zip originales/fomento_transit
py -3 limpiar_grafos.py originales --salida datos_nuevos
```

**macOS y Ubuntu**

```bash
python3 -m zipfile -e Renfe_Originales.zip originales
python3 -m zipfile -e originales/google_transit.zip originales/google_transit
python3 -m zipfile -e originales/fomento_transit.zip originales/fomento_transit
python3 limpiar_grafos.py originales --salida datos_nuevos
```

Si ya existe `datos_nuevos`, elige otro nombre en `--salida`. Para probar los datos recién generados, ejecuta `.\grafos.exe datos_nuevos` en Windows o `./a.out datos_nuevos` en macOS y Ubuntu. Las gráficas del paso 5 utilizan la carpeta `datos_grafo`.

## 4. Ejecutar el programa y consultar un recorrido

Si ya tienes el menú en pantalla, continúa con `resumen`. Para abrirlo desde la terminal utiliza la orden correspondiente a tu sistema.

| Sistema | Orden |
|---|---|
| Windows · PowerShell de VS Code | `.\grafos.exe` |
| macOS y Ubuntu | `./a.out` |

Al terminar de cargar los datos, el programa muestra automáticamente el menú de comandos. Escribe `resumen` y pulsa Intro. Deberías obtener 1.470 estaciones, 3.893 arcos dirigidos, 73.534 circulaciones y 936.668 tramos con horario.

A continuación, escribe este comando dentro del programa.

```text
comparar 24 15
```

El **24** indica que queremos quedarnos al menos 24 horas en cada ciudad. El **15** es el margen general en minutos que dejamos para cambiar de tren. Cuando existe una regla específica de transbordo se utiliza el tiempo de esa regla.

| Estrategia | Ciudades visitadas | Tramos | Trenes | Transbordos | Regreso a Murcia |
|---|---:|---:|---:|---:|---|
| BPA | 9 | 31 | 18 | 8 | 06/01/2027 08:04 |
| Dijkstra | 7 | 29 | 13 | 5 | 06/01/2027 17:53 |
| CSA | 12 | 65 | 17 | 4 | 06/01/2027 12:46 |

Los totales incluyen la vuelta. Los transbordos cuentan los cambios de tren dentro de cada etapa. El tiempo de ejecución en milisegundos puede variar entre equipos y ejecuciones.

Para ver en qué trenes viajamos, dónde cambiamos de tren y a qué hora llegamos a cada ciudad, escribe `circuito csa 24 15`. Deberías ver que el primer tren sale de Murcia del Carmen a las 06:26 y llega a Valladolid a las 10:25 del 23 de diciembre.

### Comandos disponibles dentro del programa

| Comando | Resultado |
|---|---|
| `resumen` | Muestra el tamaño de la red, las fechas y la estación de origen. |
| `candidatas` | Muestra las estaciones de las ciudades seleccionadas y Murcia del Carmen. |
| `circuito bpa 24 15` | Da prioridad a los caminos con menos tramos entre paradas. |
| `circuito dijkstra 24 15` | Da prioridad a la menor suma de las duraciones mínimas de los tramos. |
| `circuito csa 24 15` | Da prioridad a la hora de llegada más temprana según los horarios. |
| `comparar 24 15` | Muestra las medidas y el orden de las visitas de las tres estrategias. |
| `salir` | Cierra el programa y devuelve el control a la terminal. |

Se pueden cambiar los dos números. Por ejemplo, `comparar 12 30` reserva 12 horas por ciudad y deja 30 minutos de margen general. Con los datos incluidos se admiten valores enteros de 1 a 360 horas y de 1 a 60 minutos.

**Antes de continuar, escribe `salir` y pulsa Intro.** Volverás a la terminal, donde ya puedes ejecutar las órdenes de Python.

## 5. Repetir los 27 circuitos y generar las gráficas

Para dibujar las gráficas usamos **Matplotlib**. Instalaremos esta biblioteca en una carpeta llamada `.venv` para que solo afecte a este proyecto. Si todavía no tienes Python, consulta el principio del paso 3.

### Windows · PowerShell de VS Code

Cuando hayas salido del menú, ejecuta estas tres órdenes en la misma terminal. La primera crea el entorno, la segunda instala Matplotlib y la tercera genera las gráficas. Si ya preparaste el entorno, solo necesitas la última orden.

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install matplotlib
.\.venv\Scripts\python.exe visualizar.py
```

El script usa `g++` para volver a compilar `grafos.exe`. Cierra cualquier otra copia del programa antes de ejecutarlo.

### macOS y Ubuntu

La primera vez, ejecuta las tres órdenes. En adelante basta con la última.

```bash
python3 -m venv .venv
.venv/bin/python -m pip install matplotlib
.venv/bin/python visualizar.py
```

### Comprobaciones

El programa combina tres estancias (12, 24 y 48 horas), tres márgenes de transbordo (5, 15 y 30 minutos) y las tres estrategias. Comprueba los viajes contra los CSV, las estancias, los transbordos, que las ciudades no se repitan y que se regrese a Murcia dentro del plazo.

Al terminar aparecerá **«27 circuitos comprobados»**. Abre la carpeta `visualizaciones` para ver las cinco imágenes. Se guardan directamente en esa carpeta y se sustituyen cada vez que vuelvas a ejecutar el script.

| Archivo | Contenido |
|---|---|
| `01_itinerarios.png` | Mapas con el orden de las visitas y la vuelta a Murcia. |
| `02_visitas.png` | Número de visitas en los 27 circuitos. |
| `03_tiempos.png` | Distribución de las 360 horas disponibles. |
| `04_medias.png` | Medias por visita, excluyendo el regreso a Murcia. |
| `05_esperas.png` | Espera más larga de cada recorrido y su proporción sobre la espera total. |

### Resultados que se deben obtener

Cada celda indica cuántas ciudades se visitan con márgenes de **5, 15 y 30 minutos**, en ese orden. Las figuras 1, 3, 4 y 5 corresponden al caso de 24 horas y 15 minutos.

| Estancia por ciudad | BPA | Dijkstra | CSA |
|---|---|---|---|
| 12 horas | 13 / 13 / 13 | 9 / 9 / 9 | 17 / 17 / 16 |
| 24 horas | 9 / 9 / 9 | 7 / 7 / 7 | 12 / 12 / 12 |
| 48 horas | 6 / 6 / 6 | 6 / 6 / 6 | 6 / 6 / 6 |

## Si algo falla

- **Windows no reconoce `g++`.** Si acabas de instalar el compilador, cierra todas las ventanas de VS Code y vuelve a abrir la carpeta. Comprueba `g++ --version` en una terminal nueva. Si tampoco está disponible `winget`, consulta la [instalación de WinGet](https://learn.microsoft.com/es-es/windows/package-manager/winget/).
- **PowerShell no encuentra `.\grafos.exe`.** Comprueba con `dir` que estás en la carpeta de `main.cpp` y revisa si la orden de compilación mostró algún error.
- **El programa muestra el menú cuando escribes una orden de Python.** Escribe `salir` y repite la orden en la terminal.
- **Aparece `No se pudieron cargar los datos`.** Comprueba que `datos_grafo` esté en la carpeta desde la que ejecutas el programa y que contenga los seis CSV.
- **Aparece `No module named matplotlib`.** Repite las órdenes del paso 5 para tu sistema usando el Python de `.venv`.

## Procedencia de los datos

Utilizamos los [horarios de alta velocidad, larga distancia y media distancia](https://data.renfe.com/es/dataset/horarios-de-alta-velocidad-larga-distancia-y-media-distancia), los [horarios de Cercanías y Rodalies](https://data.renfe.com/es/dataset/horarios-cercanias) y el [listado de estaciones](https://data.renfe.com/dataset/estaciones-listado-completo) de Renfe. Renfe actualiza los horarios periódicamente. Para repetir los resultados de la memoria utiliza los datos del proyecto correspondientes al periodo del 23 de diciembre de 2026 al 6 de enero de 2027.
