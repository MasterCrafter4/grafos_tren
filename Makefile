a.out: main.o estacion.o grafo.o horario.o lectura.o
	g++ main.o estacion.o grafo.o horario.o lectura.o -o a.out

main.o: main.cpp horario.h grafo.h estacion.h
	g++ -c main.cpp

estacion.o: estacion.cpp estacion.h
	g++ -c estacion.cpp

grafo.o: grafo.cpp grafo.h estacion.h
	g++ -c grafo.cpp

horario.o: horario.cpp horario.h grafo.h estacion.h
	g++ -c horario.cpp

lectura.o: lectura.cpp horario.h grafo.h estacion.h
	g++ -c lectura.cpp