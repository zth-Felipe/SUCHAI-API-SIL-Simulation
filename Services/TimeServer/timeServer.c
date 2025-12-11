//
// Created by zth-felipe on 07-11-25.
//

#include "timeServer.h"

// --- Principal thread: Configuration ---
/**
 * Esta es la función main() correcta.
 * Su trabajo es configurar ZMQ, inicializar el mutex
 * y lanzar los otros dos hilos.
 */
int main(void){
    void *context = zmq_ctx_new();
    void *publisher = zmq_socket(context, ZMQ_PUB);

    char endpoint[256];
    sprintf(endpoint, "tcp://*:%s", TIME_SERVER_PORT);

    if (zmq_bind(publisher, endpoint) != 0) {
        perror("zmq_bind falló");
        return -1;
    }
    printf("Time Server (Multihilo) publicando en el puerto %s...\n", TIME_SERVER_PORT);

    // Inicializar el Mutex (¡Esto faltaba!)
    if (pthread_mutex_init(&g_time_mutex, NULL) != 0) {
        printf("Error al inicializar el mutex\n");
        return -1;
    }

    // Create the threads
    pthread_t sim_thread_id;
    pthread_t pub_thread_id;

    // Fijar la velocidad aquí. En el futuro, un socket REP
    // podría recibir comandos para cambiar g_simulation_speed.
    // g_simulation_speed = 1.0; // Velocidad 1x

    // Lanzar el hilo de simulación
    if (pthread_create(&sim_thread_id, NULL, simulation_loop, NULL) != 0) {
        perror("Error al crear el hilo de simulación");
        return -1;
    }

    // Lanzar el hilo publicador, pasándole el socket
    if (pthread_create(&pub_thread_id, NULL, publisher_loop, publisher) != 0) {
        perror("Error al crear el hilo publicador");
        return -1;
    }

    // Esperar a que los hilos terminen (nunca lo harán)
    pthread_join(sim_thread_id, NULL);
    pthread_join(pub_thread_id, NULL);

    // Limpieza
    pthread_mutex_destroy(&g_time_mutex);
    zmq_close(publisher);
    zmq_ctx_destroy(context);
    return 0;
}