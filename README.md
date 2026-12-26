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

### Abrir la terminal en la carpeta del proyecto

- **macOS.** En Finder, haz clic derecho sobre la carpeta descomprimida y selecciona **Nueva terminal en la carpeta**. Según tu versión puede estar dentro de **Servicios**.
- **Ubuntu.** Abre la carpeta, haz clic derecho en un espacio vacío y selecciona **Abrir en una terminal**.
- **Windows.** Para seguir estas instrucciones utiliza Ubuntu mediante [WSL](https://learn.microsoft.com/es-es/windows/wsl/install), que permite ejecutar Linux en Windows. Una vez instalado, abre la carpeta descomprimida en el Explorador de archivos, escribe `wsl` en la barra de direcciones y pulsa Intro. Sigue las instrucciones de Ubuntu.

Escribe lo siguiente para ver los archivos de la carpeta actual.

```bash
ls
```

Si ves `Makefile` y `main.cpp`, estás en el lugar correcto. Si solo aparece otra carpeta llamada `grafos_tren-main`, ábrela y vuelve a iniciar la terminal allí.

### Herramientas necesarias

Utilizamos `g++` para convertir el código en C++ en un programa que pueda ejecutar el equipo. La herramienta `make` lee el archivo `Makefile` y se encarga de compilar los módulos en el orden necesario.

Si ya tienes estas herramientas, pasa directamente a **Compilar**.

**En macOS**, ejecuta esta orden y acepta la instalación que aparecerá en pantalla.

```bash
xcode-select --install
```

**En Ubuntu o Windows con Ubuntu**, ejecuta estas órdenes. También instalan las herramientas de Python para los pasos 3 y 5. Si se solicita tu contraseña, escríbela y pulsa Intro aunque no aparezcan caracteres en pantalla.

```bash
sudo apt update
sudo apt install build-essential python3 python3-venv python3-pip
```

### Compilar

```bash
make
```

Al terminar se genera un archivo llamado `a.out`. Este es el programa que vamos a ejecutar. **Si solo quieres probarlo con los datos preparados, pasa al paso 4.**

## 3. Repetir la limpieza de los datos originales (opcional)

Para este paso y para las gráficas necesitas Python 3.9 o posterior. Comprueba qué versión tienes instalada.

```bash
python3 --version
```

Si aparece, por ejemplo, `Python 3.12.4`, puedes continuar. Si en macOS falta Python o la versión es anterior a 3.9, descarga el [instalador de Python para macOS](https://www.python.org/downloads/macos/). Después de instalarlo, vuelve a abrir la terminal en la carpeta del proyecto.

### Extraer los archivos de Renfe

Busca `Renfe_Originales.zip` junto a `limpiar_grafos.py`. Este segundo ZIP contiene los datos de Renfe que utilizamos en la práctica. Si ya tienes la carpeta `originales` descomprimida, puedes saltarte esta orden.

```bash
python3 -m zipfile -e Renfe_Originales.zip .
```

Incluye el punto del final. Indica que los archivos se extraerán en la carpeta actual. Dentro de `originales` deben quedar los siguientes elementos.

| Archivo o carpeta | Contenido |
|---|---|
| `estaciones.csv` | Listado de estaciones de Renfe. |
| `google_transit` | Horarios de alta velocidad, larga distancia y media distancia. |
| `fomento_transit` | Horarios de Cercanías y Rodalies y reglas de transbordo. |

### Volver a generar los datos del proyecto

1. En el explorador de archivos, cambia el nombre de la carpeta `datos_grafo` a `datos_referencia`. Así conservarás los resultados originales para compararlos después. El programa de limpieza necesita que el nombre `datos_grafo` esté libre.
2. Vuelve a la terminal y ejecuta la siguiente orden. Python ya incluye todo lo necesario para realizar la limpieza.

```bash
python3 limpiar_grafos.py originales
```

Espera a que termine. Se creará una nueva carpeta `datos_grafo` con seis archivos CSV. Para comprobar si coinciden con los que descargaste, ejecuta lo siguiente.

```bash
diff -rq datos_referencia datos_grafo
```

Si la terminal vuelve a permitirte escribir sin mostrar ningún mensaje, los archivos coinciden. Si la limpieza se interrumpió, puedes recuperar los datos de partida cambiando el nombre de la carpeta incompleta y devolviendo a `datos_referencia` su nombre original, `datos_grafo`. En los pasos 4 y 5 se utilizarán los datos que acabas de generar.

## 4. Ejecutar el programa y consultar un recorrido

Desde la terminal escribe lo siguiente.

```bash
./a.out
```

**El programa espera que escribas un comando aunque no aparezca ningún menú.** Escribe `resumen` y pulsa Intro. Deberías obtener 1.470 estaciones, 3.893 arcos dirigidos, 73.534 circulaciones y 936.668 tramos con horario.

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

Si te saltaste el paso 3, comprueba primero que tienes Python 3.9 o posterior con `python3 --version`. Al principio del paso 3 se explica cómo instalarlo.

Para dibujar las gráficas utilizamos **Matplotlib**, una biblioteca que añade a Python las herramientas para crear y guardar imágenes. Vamos a instalarla en un **entorno virtual**, una carpeta del proyecto en la que podemos instalar lo que necesitamos sin cambiar los paquetes de Python de otros proyectos.

### La primera vez

**1. Crea el entorno virtual.** Esta orden crea una carpeta llamada `.venv`. Es normal que no la veas en el explorador porque su nombre empieza por un punto.

```bash
python3 -m venv .venv
```

**2. Activa el entorno.** Así le indicas a esta terminal que utilice el Python de la carpeta que acabas de crear.

```bash
source .venv/bin/activate
```

Normalmente aparecerá `(.venv)` al principio de la línea. No tienes que escribirlo.

**3. Instala Matplotlib.** La herramienta `pip` descarga e instala la biblioteca. Necesitarás conexión a Internet para descargarla.

```bash
python3 -m pip install matplotlib
```

**4. Genera las gráficas.** Espera a que termine la instalación anterior y ejecuta lo siguiente.

```bash
python3 visualizar.py
```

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

### Cuando termines y cuando vuelvas a abrir el proyecto

Para dejar de utilizar el entorno virtual en la terminal, escribe lo siguiente.

```bash
deactivate
```

La carpeta y la biblioteca quedan guardadas. Si otro día quieres repetir la experimentación, abre una terminal en la misma carpeta del proyecto y ejecuta estas dos órdenes, una por una.

```bash
source .venv/bin/activate
python3 visualizar.py
```

## Si algo falla

- **El programa muestra la lista de comandos cuando escribes una orden de Python.** Escribe `salir` para volver a la terminal y repite la orden allí.
- **Aparece `No se pudieron cargar los datos`.** Comprueba que `datos_grafo` esté junto a `a.out` y que contenga los seis CSV.
- **Aparece `No module named matplotlib`.** Repite los pasos de activación del entorno e instalación de Matplotlib en la misma terminal en la que vas a generar las gráficas.

## Procedencia de los datos

Utilizamos los [horarios de alta velocidad, larga distancia y media distancia](https://data.renfe.com/es/dataset/horarios-de-alta-velocidad-larga-distancia-y-media-distancia), los [horarios de Cercanías y Rodalies](https://data.renfe.com/es/dataset/horarios-cercanias) y el [listado de estaciones](https://data.renfe.com/dataset/estaciones-listado-completo) de Renfe. Renfe actualiza los horarios periódicamente. Para repetir los resultados de la memoria utiliza los datos del proyecto correspondientes al periodo del 23 de diciembre de 2026 al 6 de enero de 2027.
