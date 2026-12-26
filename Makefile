a.out: main.o interprete.o estacion.o grafo.o horario.o circuito.o
	g++ main.o interprete.o estacion.o grafo.o horario.o circuito.o -o a.out

main.o: main.cpp interprete.h horario.h grafo.h estacion.h
	g++ -c main.cpp

interprete.o: interprete.cpp interprete.h circuito.h horario.h grafo.h estacion.h
	g++ -c interprete.cpp

estacion.o: estacion.cpp estacion.h
	g++ -c estacion.cpp

grafo.o: grafo.cpp grafo.h estacion.h
	g++ -c grafo.cpp

horario.o: horario.cpp horario.h grafo.h estacion.h
	g++ -c horario.cpp

circuito.o: circuito.cpp circuito.h horario.h grafo.h estacion.h
	g++ -c circuito.cpp
