//
// Created by felipesolis on 10-12-25.
//

#ifndef API_INTERFACE_SL_C_TIMESERVER_H
#define API_INTERFACE_SL_C_TIMESERVER_H

#include <zmq.h>
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include "config.h"

// ---- Global Data ----
double g_current_sim_time = 0.0;
double g_simulation_speed = 1.0; // 1x normal, 10x fast, 0.5x slow
pthread_mutex_t g_time_mutex;

// ---- Thread 1: simulated time ----
/**
 * Este hilo corre en bucle, actualizando el g_current_sim_time
 * basado en la velocidad de la simulación.
 */
void *simulation_loop(void *arg) {
    printf("Simulated Time Thread\n");
    printf("Tick: %dms, Sleep: %dx\n", SIM_TICK_RATE_HZ, SIM_SLEEP_USEC);
    // This is the amount of base simulation time that advances per second.
    // It is constant: 1.0 seconds of simulation for every real 1.0 second.
    const double BASE_TIME_PER_SECOND = 1.0;
    while (true) {
        // Calculate the time that progressed in this tick
        double current_speed;
        // Declare the variable before using it
        double sim_time_advance_per_tick;
        pthread_mutex_lock(&g_time_mutex);
        current_speed = g_simulation_speed;
        // It is calculated how much the simulation time advances in THIS tick.
        sim_time_advance_per_tick = (current_speed * BASE_TIME_PER_SECOND) / SIM_TICK_RATE_HZ;
        // Global time is updated
        g_current_sim_time += sim_time_advance_per_tick;
        pthread_mutex_unlock(&g_time_mutex);
        // Sleep per SIM_TICK_MS
        usleep(SIM_SLEEP_USEC);
    }
    return NULL;
}


// ---- Thread 2: ZMQ Publisher ----

/**
 * Este hilo corre en bucle, publicando la hora actual
 * a la frecuencia definida (PUBLISH_RATE_HZ).
 */
void *publisher_loop(void *arg) {
    void *publisher = (void *)arg;

    // Calcular el intervalo de publicación en microsegundos
    const long publish_interval_usec = 1000000 / PUBLISH_RATE_HZ;
    printf("Hilo Publicador (Tasa: %d Hz / cada %ld usec)\n",
           PUBLISH_RATE_HZ, publish_interval_usec);

    while (1) {
        usleep(publish_interval_usec); // Dormir hasta la próxima publicación

        double time_copy;
        double speed_copy;

        // --- SECCIÓN CRÍTICA ---
        // Bloqueamos el mutex para leer de forma segura el tiempo y la velocidad
        pthread_mutex_lock(&g_time_mutex);
        time_copy = g_current_sim_time;
        speed_copy = g_simulation_speed;
        pthread_mutex_unlock(&g_time_mutex);
        // --- FIN SECCIÓN CRÍTICA ---

        // Preparar el mensaje
        // Tópico: "sim/time", Payload: "timestamp speed"
        char message[256];
        sprintf(message, "sim/time %f %f", time_copy, speed_copy);

        // --- AGREGAR EL PRINTF AQUÍ ---
        // Imprime el tiempo actual en la consola, %f imprime 6 decimales.
        // Usamos \r (retorno de carro) para que la línea se sobrescriba.
        printf("\rSim Time: %0.3f, Speed: %0.1f", time_copy, speed_copy);
        fflush(stdout); // Forza a la consola a imprimir la línea ahora
        // -----------------------------

        // Enviar el mensaje
        zmq_send(publisher, message, strlen(message), 0);
    }
    return NULL;
}

#endif //API_INTERFACE_SL_C_TIMESERVER_H