#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
//#define tiempo 500000 // en microsegundos 500000us = 1/2s

sem_t puedeHablar; // inicializo en 1

// INICIO DE FUNCIONES PROPORCIONADAS POR EL ENUNCIADO - (ESCRIBIRLAS ANTES DE INICIO DE FUNCIONES) 
void hablarConComandanteExtraterrestre() {
    printf("Hola! Estoy hablando con el Comandante extraterrestre\n");
    //usleep(tiempo);	// simulo que tarda un tiempo en hablar el presidente con el comandante
}

void presentarseALideresMundiales() {
    printf("Hola! Me estoy presentando a los lideres mundiales\n");
}

// INICIO DE FUNCIONES
void* presidente(void* arg) {
    presentarseALideresMundiales();
    sem_wait(&puedeHablar); // espero turno
    hablarConComandanteExtraterrestre();
    sem_post(&puedeHablar); // libero turno
    pthread_exit(NULL);
}

int main() {
    int res;
    //Inicializo Semaforos
    res = sem_init(&puedeHablar,    // Inicio semaforo de "puedeHablar" (pasado por referencia)
                    0,              // Tipo de semaforo, si es 0 el semaforo es "local" para el proceso actual en otro caso el semaforo puede ser compartido entre procesos
                    1);             //valor inicial y que determina cuantos procesos pueden entrar
    if (res != 0) {
        perror("Inicializacion del semaforo ha fallado :(");
        exit(EXIT_FAILURE);
    }

    pthread_t presidentes[5];   // 5 hilos, 5 presidentes

    // Creo los 5 threads
    for(int i = 0; i < 5; i++){
        pthread_create( &presidentes[i],   	// identificador unico
                            NULL,           // atributos
                            presidente,		// funcion a ejecutar
                            NULL);          // parametro
    }

    for(int i = 0; i < 5; i++) {
        pthread_join(presidentes[i], NULL);
    }

    sem_destroy(&puedeHablar);

    return 0;
}
