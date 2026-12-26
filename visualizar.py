"""Elaborado con ayuda de ChatGPT. (Python 3.9+ y matplotlib). El cálculo de caminos 
y visitas permanece íntegramente en C++. Recrea los PNG en visualizaciones/ y muestra 
las comprobaciones en la terminal.
"""
import csv
import re
import subprocess
import sys
from collections import defaultdict
from datetime import datetime, timedelta
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.colors import LinearSegmentedColormap

BASE = Path(__file__).resolve().parent
SALIDA = BASE / 'visualizaciones'
INICIO = datetime(2026, 12, 23)
FIN = datetime(2027, 1, 7)  # extremo excluido
DURACION = int((FIN - INICIO).total_seconds())
METODOS = ['BPA', 'Dijkstra', 'CSA']
HORAS, MARGENES = (12, 24, 48), (5, 15, 30)
CASO = (24, 15)


def leer_csv(nombre):
    with (BASE / 'datos_grafo' / (nombre + '.csv')).open(encoding='utf-8') as f:
        lector = csv.reader(f, delimiter=';')
        next(lector)
        yield from lector


def segundos(fecha):
    return int((datetime.fromisoformat(fecha) - INICIO).total_seconds())


def duracion(texto):
    h, m, s = map(int, texto.split(':'))
    return 3600*h + 60*m + s


def hm(t):
    return f'{t//3600} h {t//60 % 60:02d} min'


def ejecutar():
    # Una carga de la red, 27 circuitos. El comando circuito incluye los trenes
    # y la misma fila de métricas que comparar, sin duplicar la planificación.
    if sys.platform == 'win32':
        ejecutable = BASE / 'grafos.exe'
        fuentes = ['main.cpp', 'interprete.cpp', 'estacion.cpp', 'grafo.cpp',
                   'horario.cpp', 'circuito.cpp']
        subprocess.run(['g++', '-std=c++11', '-O2', '-static', *fuentes,
                        '-o', ejecutable.name], cwd=BASE, check=True)
    else:
        ejecutable = BASE / 'a.out'
        subprocess.run(['make', '-B', 'a.out'], cwd=BASE, check=True, stdout=subprocess.DEVNULL)
    casos = [(h, m, a) for h in HORAS for m in MARGENES for a in METODOS]
    ordenes = ''.join(f'circuito {a.lower()} {h} {m}\n' for h, m, a in casos)
    proceso = subprocess.run([str(ejecutable)], cwd=BASE, input=ordenes+'salir\n',
                             stdout=subprocess.PIPE, encoding='utf-8', check=True)
    bloques = proceso.stdout.split('Estancia mínima: ')[1:]
    if len(bloques) != len(casos):
        raise ValueError('Comprueba la versión del intérprete y los datos de entrada.')
    resultados = {}
    for clave, bloque in zip(casos, bloques):
        h, m, a = clave
        assert bloque.startswith(f'{h} h. Margen general: {m} min\n')
        visitas, etapas = [], []
        for linea in bloque.splitlines():
            if linea.startswith('Visita '):
                visitas.append(linea.split('. ', 1)[1])
                etapas.append([])
            elif linea == 'Regreso a Murcia':
                etapas.append([])
            elif ' -> ' in linea:
                izq, der = linea.strip().split(' -> ')
                viaje = int(re.search(r'viaje (\d+)\]$', der)[1])
                etapas[-1].append((viaje, segundos(izq[:19]), segundos(der[:19])))
        fila = bloque.split('Ejec. ms\n')[-1].splitlines()[0].split()
        assert fila[0] == a and len(visitas) == int(fila[1]) == len(set(visitas)) > 0
        assert len(etapas) == len(visitas) + 1 and all(etapas)
        r = dict(ciudades=visitas, etapas=etapas, n=len(visitas), tramos=int(fila[2]),
                 trenes=int(fila[3]), cambios=int(fila[4]), movimiento=duracion(fila[5]),
                 espera=duracion(fila[6]), estancia=duracion(fila[7]),
                 regreso=segundos(' '.join(fila[8:10])), ms=float(fila[10]))
        resultados[clave] = r
    return resultados


def verificar(resultados):
    # Reconstruir cada tren con su id y sus horas exactas. Se conservan las
    # paradas intermedias aunque no sea posible subir o bajar en ellas.
    vertices = {int(f[0]): f for f in leer_csv('vertices')}
    murcia = next(i for i, f in vertices.items() if f[9] == '1')
    rutas = {int(f[0]): f[4] for f in leer_csv('viajes')}
    reglas = list(leer_csv('transbordos'))
    usados = {v for r in resultados.values() for etapa in r['etapas'] for v, _, _ in etapa}
    trenes = defaultdict(list)
    for f in leer_csv('aristas'):
        if int(f[5]) in usados:
            trenes[int(f[5])].append(tuple(map(int, f)))
    for (horas, margen, algoritmo), r in resultados.items():
        anterior, disponible = murcia, 0
        r['caminos'], r['pausas'], r['medidas'] = [], [], []
        for j, etapa in enumerate(r['etapas']):
            camino, mov, num, espera = [], 0, 0, 0
            for k, (v, s, l) in enumerate(etapa):
                lista = trenes[v]
                ini = next(i for i, f in enumerate(lista) if f[2] == s and f[7])
                fin = next(i for i, f in enumerate(lista) if i >= ini and f[3] == l and f[8])
                filas = lista[ini:fin+1]
                origen = filas[0][0]
                assert s >= disponible
                if k == 0:
                    assert anterior == origen
                else:
                    minimo = margen*60 if anterior == origen else DURACION
                    for a, b, de, a_ruta, _, _, _, t in reglas:
                        if int(a) == anterior and int(b) == origen and de in ('', rutas[etapa[k-1][0]]) and a_ruta in ('', rutas[v]):
                            minimo = int(t)
                    assert s-disponible >= minimo
                r['pausas'].append((s-disponible, vertices[anterior][2], disponible, s, k))
                espera += s-disponible
                for pos, f in enumerate(filas):
                    if pos:
                        assert filas[pos-1][1] == f[0]
                        espera += f[2] - filas[pos-1][3]
                    camino.append((f[0], f[1]))
                    mov += f[4]
                    num += 1
                anterior, disponible = filas[-1][1], l
            r['caminos'].append(camino)
            r['medidas'].append((num, mov, espera, len(etapa)-1))
            if j < r['n']:
                assert vertices[anterior][8] == r['ciudades'][j]
                disponible += horas*3600
        assert anterior == murcia and disponible == r['regreso'] < DURACION
        assert r['estancia'] == horas*3600*r['n']
        assert r['trenes'] == r['cambios'] + r['n'] + 1
        assert tuple(map(sum,zip(*r['medidas']))) == (r['tramos'],r['movimiento'],r['espera'],r['cambios'])
        assert r['movimiento'] + r['espera'] + r['estancia'] == r['regreso']
        print(horas, margen, algoritmo, r['n'], 'visitas |', r['tramos'], 'tramos |',
              r['trenes'], 'trenes |', r['cambios'], 'transbordos |',
              hm(r['movimiento']), 'de movimiento |', hm(r['espera']), 'de espera |',
              hm(r['estancia']), 'de estancia | regreso', INICIO + timedelta(seconds=r['regreso']), '|',
              r['ms'], 'ms |', ' → '.join(['Murcia']+r['ciudades']+['Murcia']))
    return vertices


# Fuente: github.com/johan/world.geo.json, countries/ESP.geo.json.
PENINSULA = [
    (-9.0348, 41.8806), (-8.9844, 42.5928), (-9.3929, 43.0266), (-7.9782, 43.7483),
    (-6.7545, 43.5679), (-5.4119, 43.5742), (-4.3478, 43.4034), (-3.5175, 43.4559),
    (-1.9014, 43.4228), (-1.5028, 43.034), (0.338, 42.5795), (0.7016, 42.7957),
    (1.8268, 42.3434), (2.986, 42.473), (3.0395, 41.8921), (2.0918, 41.2261),
    (0.8105, 41.0147), (0.7213, 40.6783), (0.1067, 40.1239), (-0.2787, 39.31),
    (0.1113, 38.7385), (-0.4671, 38.2924), (-0.6834, 37.6424), (-1.4384, 37.4431),
    (-2.1465, 36.6741), (-3.4158, 36.6589), (-4.3689, 36.6778), (-4.9952, 36.3247),
    (-5.3772, 35.9468), (-5.8664, 36.0298), (-6.2367, 36.3677), (-6.5202, 36.9429),
    (-7.4537, 37.0978), (-7.5371, 37.4289), (-7.1665, 37.8039), (-7.0293, 38.0758),
    (-7.3741, 38.3731), (-7.098, 39.0301), (-7.4986, 39.6296), (-7.0666, 39.7119),
    (-7.0264, 40.1845), (-6.864, 40.3309), (-6.8511, 41.1111), (-6.3891, 41.3818),
    (-6.6686, 41.8834), (-7.2513, 41.9183), (-7.4225, 41.7921), (-8.0132, 41.7909),
    (-8.2639, 42.2805), (-8.6719, 42.1347), (-9.0348, 41.8806),
]

TINTA, GRIS, LINEA = '#162e42', '#476075', '#d2dde4'
COLORES = ['#b85216', '#215ca4', '#007966']
AZUL, VERDE = COLORES[1:]
SUBTITULO = f'Estancia mínima de {CASO[0]} h por ciudad y margen general de {CASO[1]} min por transbordo.'
plt.rcParams.update({'font.family':'DejaVu Sans', 'font.size':11, 'text.color':TINTA,
                     'axes.labelcolor':TINTA, 'xtick.color':GRIS, 'ytick.color':TINTA,
                     'axes.spines.top':False, 'axes.spines.bottom':False,
                     'axes.spines.left':False, 'axes.spines.right':False,
                     'xtick.major.size':0, 'ytick.major.size':0, 'axes.axisbelow':True})


def texto(fig, x, y, s, tam=11, color=TINTA, negrita=False, alinear='left'):
    fig.text(x, y, s, fontsize=tam, color=color, va='center', ha=alinear,
             weight='bold' if negrita else 'normal')


def linea(fig, x1, y1, x2, y2, color=LINEA, ancho=.9, estilo='-'):
    fig.add_artist(Line2D([x1,x2], [y1,y2], transform=fig.transFigure, color=color,
                          lw=ancho, linestyle=estilo, solid_capstyle='butt'))


def figura(titulo, subtitulo, alto=6.3):
    fig = plt.figure(figsize=(12,alto),facecolor='white')
    texto(fig,.036,1-.38/alto,titulo,19,TINTA,True)
    texto(fig,.036,1-.81/alto,subtitulo,11.4,GRIS)
    linea(fig,.036,1-1.08/alto,.964,1-1.08/alto)
    return fig


def guardar(fig, nombre, nota):
    alto = fig.get_figheight()
    linea(fig,.036,.55/alto,.964,.55/alto)
    texto(fig,.036,.28/alto,nota,9.3,GRIS)
    fig.savefig(SALIDA / (nombre+'.png'), dpi=300, facecolor='white')
    plt.close(fig)


def mapas(base, vertices):
    fig = figura('Itinerarios desde Murcia del Carmen', SUBTITULO, 8.6)
    # Posiciones de las etiquetas para separar las estaciones próximas.
    etiquetas = {'Valladolid':(-6.3,41.1), 'Palencia':(-4.75,43.32), 'León':(-7.3,42.45),
                 'Oviedo':(-7.55,43.8), 'Gijón':(-5.95,44.44), 'Burgos':(-3.75,41.35),
                 'Vitoria':(-2.00,44.05), 'Pamplona':(-.42,43.43), 'Zaragoza':(-1.75,40.5),
                 'Lleida':(.58,42.72), 'Barcelona':(2.12,40.32), 'Girona':(3.12,43.08),
                 'Logroño':(-2.3,41.6), 'Bilbao':(-3.78,44.36)}
    def punto(i):
        return float(vertices[i][4]), float(vertices[i][3])
    for n,(a,r,color) in enumerate(zip(METODOS,base,COLORES)):
        izq = .036+n*.316
        texto(fig,izq,.827,a,15,color,True)
        texto(fig,izq+.292,.827,f"{r['n']} ciudades",11,TINTA,True,'right')
        ax=fig.add_axes([izq-.004,.413,.303,.39])
        ax.set(xlim=(-9.85,3.8),ylim=(35.6,44.98))
        ax.set_aspect(1.31)
        ax.axis('off')
        ax.fill(*zip(*PENINSULA), color='#edf2f4', ec='#aabec9',lw=1)
        for j,camino in enumerate(r['caminos']):
            regreso = j == r['n']
            for u,v in camino:
                ax.plot(*zip(punto(u),punto(v)),color=TINTA if regreso else color,
                        lw=1.6 if regreso else 2.2,ls=(0,(3,1.8)) if regreso else '-',
                        solid_capstyle='round',zorder=3 if regreso else 2)
        for j,(ciudad,camino) in enumerate(zip(r['ciudades'],r['caminos']),1):
            x,y = punto(camino[-1][1])
            xx,yy = etiquetas.get(ciudad,(x,y+.75))
            ax.plot([x,xx],[y,yy],color=color,lw=.9,zorder=4)
            ax.scatter(x,y,s=17,color=color,edgecolor='white',linewidth=.65,zorder=5)
            ax.scatter(xx,yy,s=200,color=color,edgecolor='white',linewidth=.8,zorder=6)
            ax.text(xx,yy,str(j),color='white',ha='center',va='center',weight='bold',size=8.2,zorder=7)
        x,y = punto(r['caminos'][0][0][0])
        ax.scatter(x,y,s=42,color=TINTA,marker='D',edgecolor='white',zorder=6)
        ax.text(x-.39,y-.32,'Murcia',ha='right',size=9.4,weight='bold')
        linea(fig,izq,.395,izq+.292,.395,color,1.5)
        for j,ciudad in enumerate(r['ciudades']):
            x = izq+.152*(j//6)
            y = .358-.041*(j%6)
            texto(fig,x,y,str(j+1),10,color,True)
            texto(fig,x+.025,y,ciudad,10)
    linea(fig,.038,.092,.075,.092,TINTA,1.6,'--')
    texto(fig,.083,.092,'Vuelta a Murcia',9.8)
    texto(fig,.27,.092,'Los números indican el orden de visita. Las líneas unen paradas y aproximan el trazado.',9.8,GRIS)
    guardar(fig,'01_itinerarios','Fuente: horarios de Renfe y coordenadas de las estaciones. Contorno peninsular simplificado de world.geo.json.')


def visitas(datos):
    fig = figura('Ciudades visitadas en los 27 circuitos',
                 'Cada celda indica cuántas ciudades se visitaron antes de regresar a Murcia.',5.85)
    escala=LinearSegmentedColormap.from_list('visitas',['#eef3f6','#b0d7dc','#529baa','#105674'])
    valores=[r['n'] for r in datos.values()]
    minimo,maximo=min(valores),max(valores)
    texto(fig,.036,.686,'Estancia',11,TINTA,True)
    texto(fig,.036,.64,'mínima',11,TINTA,True)
    for i,h in enumerate(HORAS):
        texto(fig,.076,.552-i*.146,f'{h} h',13,TINTA,True,'center')
    for n,(a,color) in enumerate(zip(METODOS,COLORES)):
        x = .135 + n*.283
        texto(fig,x+.129,.75,a,14,color,True,'center')
        ax=fig.add_axes([x,.187,.26,.438])
        for j,m in enumerate(MARGENES):
            texto(fig,x+.26*(j+.5)/3,.669,f'{m} min',10.7,GRIS,True,'center')
            for i,h in enumerate(HORAS):
                v=datos[h,m,a]['n']
                z=(v-minimo)/max(1,maximo-minimo)
                ax.add_patch(plt.Rectangle((j,i),1,1,fc=escala(z),ec='white',lw=3))
                ax.text(j+.5,i+.5,str(v),ha='center',va='center',fontsize=18,
                        color='white' if z>.62 else TINTA,weight='bold')
        ax.set(xlim=(0,3),ylim=(3,0))
        ax.axis('off')
    texto(fig,.135,.141,'Las columnas indican el margen de transbordo. Un tono más oscuro indica más visitas.',10,GRIS)
    guardar(fig,'02_visitas','Fuente: horarios de Renfe, del 23 de diciembre de 2026 al 6 de enero de 2027. Murcia queda fuera del recuento.')


def tiempos(base):
    fig=figura('Distribución de las 360 horas de vacaciones',SUBTITULO,6.45)
    colores=[VERDE, '#e9a43c', AZUL, '#d6dfe7']
    nombres=['Estancia mínima','Espera','Movimiento','Tiempo restante']
    filas=[[r['estancia'],r['espera'],r['movimiento'],DURACION-r['regreso']] for r in base]
    ax=fig.add_axes([.146,.537,.81,.26])
    for i,(a,fila) in enumerate(zip(METODOS,filas)):
        inicio=0
        for cantidad,color in zip(fila,colores):
            ax.barh(i,cantidad/3600,height=.58,left=inicio,fc=color,edgecolor='white',lw=.8)
            inicio+=cantidad/3600
        ax.text(-4,i,a,ha='right',va='center',fontsize=11.5,weight='bold')
    ax.set(xlim=(0,360),ylim=(2.5,-.5),yticks=[],xticks=range(0,361,60))
    ax.set_xticklabels([f'{x} h' for x in range(0,361,60)],fontsize=9.5)
    ax.grid(axis='x',color=LINEA,lw=.7)
    for j,(nombre,c) in enumerate(zip(nombres,colores)):
        x=.177+j*.203
        linea(fig,x,.404,x+.015,.404,c,8)
        texto(fig,x+.023,.404,nombre,10.4,TINTA,True)
    for i,(a,fila) in enumerate(zip(METODOS,filas)):
        y=.332-i*.068
        linea(fig,.036,y+.035,.964,y+.035)
        texto(fig,.043,y,a,10.7,TINTA,True)
        for j,t in enumerate(fila):
            texto(fig,.177+j*.203,y,hm(t),10.7)
    texto(fig,.036,.123,'La espera incluye el tiempo antes de salir, las paradas a bordo, los enlaces y el exceso sobre la estancia mínima.',9.8,GRIS)
    guardar(fig,'03_tiempos','Fuente: horarios de Renfe. El tiempo restante se cuenta desde la llegada a Murcia hasta las 00:00 del 7 de enero de 2027.')


def medias(base):
    fig=figura('Coste medio de llegar a una ciudad',
               'Cada etapa termina en una visita. Se excluye la vuelta a Murcia, que siempre utiliza CSA.',6.6)
    titulos=['Tramos por etapa','Movimiento por etapa (min)','Espera por etapa (h)','Transbordos por etapa']
    # Desde Murcia hasta la última visita, sin mezclar el regreso con las idas.
    promedios=[[sum(col)/r['n']/unidad for col,unidad in zip(zip(*r['medidas'][:-1]),[1,60,3600,1])] for r in base]
    for j,titulo in enumerate(titulos):
        x=.042+.485*(j%2)
        y=.752-.335*(j//2)
        texto(fig,x,y,titulo,12,TINTA,True)
        ax=fig.add_axes([x+.099,y-.259,.327,.218])
        tope=max(f[j] for f in promedios)
        for i,(a,c,f) in enumerate(zip(METODOS,COLORES,promedios)):
            ax.barh(i,f[j],height=.52,color=c)
            ax.text(-.04*tope,i,a,ha='right',va='center',fontsize=10.4)
            numero= f'{f[j]:.1f}' if j==1 else f'{f[j]:.2f}'
            ax.text(f[j]+.03*tope,i,numero.replace('.',','),va='center',weight='bold',fontsize=10.5)
        ax.set(ylim=(2.5,-.5),xlim=(0,tope*1.25)); ax.axis('off')
    linea(fig,.50,.156,.50,.781)
    linea(fig,.036,.465,.964,.465)
    b, d, c = (r['n'] for r in base)
    guardar(fig,'04_medias',f'Fuente: estancia de {CASO[0]} h y margen de {CASO[1]} min. Se promedian {b} etapas de BPA, {d} de Dijkstra y {c} de CSA, con destinos distintos.')


def pausas(base):
    fig=figura('La espera más larga de cada circuito',SUBTITULO,6.3)
    texto(fig,.037,.746,'Estrategia',10,GRIS,True)
    texto(fig,.169,.746,'Dónde se espera',10,GRIS,True)
    texto(fig,.435,.746,'Pausa más larga y resto de la espera',10,GRIS,True)
    texto(fig,.96,.746,'Proporción',10,GRIS,True,'right')
    ax=fig.add_axes([.435,.222,.394,.477])
    for i,(a,c,r) in enumerate(zip(METODOS,COLORES,base)):
        t,lugar,desde,hasta,cambio=max(r['pausas'])
        y=.699-(i+.5)*.159
        texto(fig,.036,y,a,11.5,c,True)
        texto(fig,.169,y+.023,lugar,11.5,TINTA,True)
        tipo = 'Transbordo' if cambio else ('Tras la estancia' if desde else 'Antes de salir')
        texto(fig,.169,y-.026,tipo,9.5,GRIS)
        ax.barh(i,r['espera']/3600,color='#dce5eb',height=.32)
        ax.barh(i,t/3600,color=c,height=.32)
        ax.text(0,i-.285,hm(t),color=c,weight='bold',va='center',size=10.5)
        texto(fig,.96,y,f'{100*t/r["espera"]:.1f} %'.replace('.',','),12,TINTA,True,'right')
    ax.set(yticks=[],ylim=(2.5,-.5),xlim=(0,180),xticks=[0,60,120,180])
    ax.set_xticklabels(['0 h','60 h','120 h','180 h'],fontsize=9.4)
    ax.grid(axis='x',color=LINEA,lw=.7)
    texto(fig,.036,.131,'El color marca la pausa más larga antes de tomar un tren. El porcentaje se calcula sobre la espera total de cada circuito.',9.6,GRIS)
    guardar(fig,'05_esperas','Fuente: horarios de Renfe. La espera empieza al completar la estancia mínima o, en un transbordo, al bajar del tren.')


if __name__ == '__main__':
    resultados = ejecutar()
    vertices = verificar(resultados)
    base = [resultados[CASO+(a,)] for a in METODOS]
    SALIDA.mkdir(exist_ok=True)
    mapas(base,vertices)
    visitas(resultados)
    tiempos(base)
    medias(base)
    pausas(base)
    print('27 circuitos comprobados. Figuras en',SALIDA)
