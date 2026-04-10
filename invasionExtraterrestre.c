#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>

#define cant_presidentes 5
#define cant_total_naves 33
#define cant_megaciudades 33

int naves_en_posicion = 0;
int ciudades_derrotadas = 0;
pthread_mutex_t mutex_contador;

sem_t videoconferencia;
sem_t ataque;     // Controla que el ataque inicie solo cuando todas las naves lleguen
sem_t posicionNaves; // Controla que las naves no ataquen antes de estar todas en posición
sem_t caidaDeCiudades;// Controla que la nave nodriza no descienda antes de que todas las ciudades sean derrotadas
sem_t descensoComandanteExtraterrestre;// Controla que el comandante extraterrestre no hable con los presidentes antes de que estos se presenten
sem_t puedeHablar;// Funciona como un Mutex para que solo un presidente hable a la vez
sem_t permiso_descenso;// Bloquea a la Nave Nodriza hasta el fin del combate


// Funciones del enunciado
void hablarConComandanteExtraterrestre() { printf("Presidente hablando con Comandante...\n"); }
void presentarseALideresMundiales() { printf("Presidente presentándose...\n"); }
void tomarPosicionEnMegaCiudad(long id) { printf("Nave %ld en posición.\n", id); }
void atacarMegaciudad(long id) { printf("Nave %ld: ¡FUEGO!\n", id); }
void iniciarProtocoloDefensivo() { printf("Ciudad: Iniciando defensa...\n"); }
void contraatacarNaves() { printf("Ciudad: Contraatacando (ineficaz)...\n"); }
void perderBatalla() { printf("Ciudad: HEMOS PERDIDO.\n"); }
void descenderATierra() { printf("--- Nave Nodriza descendiendo a la Tierra ---\n"); }
void abrirCompuertas() { printf("Compuertas abiertas... ¡Polen detectado!\n"); }
void abandonarTierra() { printf("--- ORDEN DE EVACUACIÓN: Todas las naves huyen ---\n"); }

// INICIO DE FUNCIONES
void *presidente(void *arg)
{
    presentarseALideresMundiales();// El presidente se presenta a los líderes mundiales
    sem_wait(&puedeHablar); // El presidente espera su turno para hablar con el comandante extraterrestre
    hablarConComandanteExtraterrestre();// El presidente habla con el comandante extraterrestre
    sem_post(&puedeHablar); // El presidente libera el turno para que otro presidente pueda hablar con el comandante extraterrestre
    pthread_exit(NULL);
}

void *nave(void *arg)
{
    long id =(long)arg;// ID de la nave, pasado como argumento al crear el thread

    // 1. Llegar a la posicion
    tomarPosicionEnMegaCiudad(id); // La nave toma posición sobre la megaciudad

    // 2. Logica de Barrera (Avisar que llegua)
    pthread_mutex_lock(&mutex_contador); // Bloqueo el mutex para modificar el contador de naves en posición
    naves_en_posicion++; 
    if (naves_en_posicion == cant_total_naves)// Si esta es la última nave en llegar, libera el ataque
    {
        printf("--- todas las naves en posicion, comandante da la orden ---\n");
        sem_post(&ataque);
    }
    pthread_mutex_unlock(&mutex_contador);// Desbloqueo el mutex después de modificar el contador

    // 3. Esperar la orden
    sem_wait(&ataque);// La nave espera la orden de ataque, que solo se da cuando todas las naves están en posición
    sem_post(&ataque); // "Cascada": libero a la siguiente nave para que todas ataquen

    atacarMegaciudad(id); // La nave ataca la megaciudad

    iniciarProtocoloDefensivo(); // La ciudad inicia su protocolo defensivo
    contraatacarNaves();// La ciudad contraataca, aunque es ineficaz
    perderBatalla();// La ciudad pierde la batalla

    pthread_mutex_lock(&mutex_contador);// Bloqueo el mutex para modificar el contador de ciudades derrotadas
    ciudades_derrotadas++;
    if (ciudades_derrotadas == cant_total_naves) {// Si esta es la última ciudad derrotada, libera el descenso de la nave nodriza   
        sem_post(&permiso_descenso); // Despierta a la nave nodriza
    }
    pthread_mutex_unlock(&mutex_contador); // Desbloqueo el mutex después de modificar el contador

    pthread_exit(NULL);
    
}

void* naveNodriza(void* arg){
    sem_wait(&permiso_descenso); // Espera a que todas las ciudades sean derrotadas

    descenderATierra();// La nave nodriza desciende a la Tierra
    abrirCompuertas();// La nave nodriza abre sus compuertas, liberando el polen que aniquila toda forma de vida en la Tierra   
    abandonarTierra();// La nave nodriza abandona la Tierra, ordenando a todas las naves que huyan
    
    pthread_exit(NULL);     

}

int main()
{
    pthread_t presidentes[cant_presidentes];
    pthread_t naves[cant_total_naves];
    pthread_t nodriza;



    pthread_mutex_init(&mutex_contador, NULL); // puede causar comportamiento indefinido si fallla.

    // Inicializo semáforos
    
   
    int res;
    //Inicializo Semaforos
    res = sem_init(&puedeHablar,    // Inicio semaforo de "puedeHablar" (pasado por referencia)
                    0,              // Tipo de semaforo, si es 0 el semaforo es "local" para el proceso actual en otro caso el semaforo puede ser compartido entre procesos
                    1);             //valor inicial y que determina cuantos procesos pueden entrar
    if (res != 0) {
        perror("Inicializacion del semaforo ha fallado :(");
        exit(EXIT_FAILURE);
    }


    res = sem_init(&ataque, 0, 0); // Inicializo semáforo de ataque en 0 (las naves esperan la orden)
    if (res != 0) {
        perror("Inicializacion del semaforo de ataque ha fallado :(");
        exit(EXIT_FAILURE);
    }
    
    res = sem_init(&permiso_descenso, 0, 0); // Inicializo semáforo de permiso de descenso en 0 (la nave nodriza espera a que todas las ciudades sean derrotadas)
    if (res != 0) {
        perror("Inicializacion del semaforo de permiso de descenso ha fallado :(");
        exit(EXIT_FAILURE);
    }   

    // Creo los 5 threads de presidentes
    for (long i = 0; i < cant_presidentes; i++)
    {
        pthread_create(&presidentes[i], NULL, presidente, NULL);
    }

    // Creo los 33 threads de naves
    for (long i = 0; i < cant_total_naves; i++)
    {
        pthread_create(&naves[i], NULL, nave, (void *)i);
    }   

    // Creo el thread de la nave nodriza
    pthread_create(&nodriza, NULL, naveNodriza, NULL);  

    // Espero a los presidentes
    for (long i = 0; i < cant_presidentes; i++)
    {
        pthread_join(presidentes[i], NULL);
    }

    // Espero a las naves
    for (long i = 0; i < cant_total_naves; i++)
    {
        pthread_join(naves[i], NULL);
    }

    // Espero a la nave nodriza
    pthread_join(nodriza, NULL);

    // Destruyo semáforos
    sem_destroy(&puedeHablar);
    sem_destroy(&ataque);
    sem_destroy(&permiso_descenso);
    pthread_mutex_destroy(&mutex_contador); // Se destruye el mutex aquí



    return 0;
}
