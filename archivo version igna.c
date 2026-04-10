#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
//#define tiempo 500000 // en microsegundos 500000us = 1/2s

sem_t puedeHablar; // inicializo en 1
sem_t sem_ataque;           // Semaforo para dar la orden de ataque (inicia en 0) [cite: 38]
int naves_en_posicion = 0;   // Contador de naves que llegaron [cite: 36]
pthread_mutex_t mutex_contador = PTHREAD_MUTEX_INITIALIZER; //para proteger el contador

// INICIO DE FUNCIONES PROPORCIONADAS POR EL ENUNCIADO - (ESCRIBIRLAS ANTES DE INICIO DE FUNCIONES) 
void hablarConComandanteExtraterrestre() {
    printf("Hola! Estoy hablando con el Comandante extraterrestre\n");
    //usleep(tiempo);	// simulo que tarda un tiempo en hablar el presidente con el comandante
}

void presentarseALideresMundiales() {
    printf("Hola! Me estoy presentando a los lideres mundiales\n");
}

void tomarPosicionEnMegaCiudad(long id) {
    printf("Nave Destructora %ld: Asumiendo posicion sobre la megaciudad...\n", id); /* [cite: 35, 36] */
}

void atacarMegaciudad(long id) {
    printf("Nave Destructora %ld: FUEGO, Atacando megaciudad en simultaneo.\n", id); /* [cite: 37, 38] */
}
// INICIO DE FUNCIONES
void* presidente(void* arg) {
    presentarseALideresMundiales();
    sem_wait(&puedeHablar); // espero turno
    hablarConComandanteExtraterrestre();
    sem_post(&puedeHablar); // libero turno
    pthread_exit(NULL);
}

void* nave(void* arg) {
    long id = (long)arg;

    // 1. Llegar a la posicion
    tomarPosicionEnMegaCiudad(id); /* [cite: 46] */

    // 2. Logica de Barrera (Avisar que llegua)
    pthread_mutex_lock(&mutex_contador);
    naves_en_posicion++;
    if (naves_en_posicion == 33) {
        printf("--- todas las naves en posicion, comandante da la orden ---\n"); /* [cite: 38] */
        sem_post(&sem_ataque); // La ultima nave libera el ataque /* [cite: 38] */
    }
    pthread_mutex_unlock(&mutex_contador);

    // 3. Esperar la orden 
    sem_wait(&sem_ataque); 
    sem_post(&sem_ataque); // "Cascada": libero a la siguiente nave para que todas ataquen [cite: 38]

    atacarMegaciudad(id); /* [cite: 46] */

    
    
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
    // Inicializo semáforo de ataque en 0 (las naves esperan la orden)
    sem_init(&sem_ataque, 0, 0);

    pthread_t presidentes[5];   // 5 hilos, 5 presidentes
    pthread_t naves[33];        // 33 hilos, 33 naves destructoras

    // Creo los 5 threads
    for(int i = 0; i < 5; i++){
        pthread_create( &presidentes[i],   	// identificador unico
                            NULL,           // atributos
                            presidente,		// funcion a ejecutar
                            NULL);          // parametro
    }

    // Creo los 33 threads de naves /* [cite: 35, 48] */
    for(long i = 0; i < 33; i++){
        pthread_create(&naves[i], NULL, nave, (void*)i);
    }

    for(int i = 0; i < 5; i++) {
        pthread_join(presidentes[i], NULL);
    }

    // Espero a las naves 
    for(int i = 0; i < 33; i++) {
        pthread_join(naves[i], NULL);
    }

    sem_destroy(&puedeHablar);
    sem_destroy(&sem_ataque);

    return 0;
}


