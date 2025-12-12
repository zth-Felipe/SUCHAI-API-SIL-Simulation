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
bool g_running = true;           // To close the program cleanly

// ---- Thread 1: simulated time ----
/**
 * This thread runs in a loop, updating g_current_sim_time
 * based on the simulation speed.
 */
void *simulation_loop(void *arg)
{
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
 * This thread runs in a loop, publishing the current time
 * at the defined frequency (PUBLISH_RATE_HZ).
 */
void *publisher_loop(void *arg)
{
    void *publisher = (void *)arg;

    // Calculate the publication interval in microseconds
    const long publish_interval_sec = 1000000 / PUBLISH_RATE_HZ;
    printf("Thread Publisher (Rate: %d Hz / every %ld sec)\n", PUBLISH_RATE_HZ, publish_interval_sec);
    while (1) {
        usleep(publish_interval_sec); // Sleep until the next post
        double time_copy;
        double speed_copy;
        // Lock the mutex to securely read the time and speed
        pthread_mutex_lock(&g_time_mutex);
        time_copy = g_current_sim_time;
        speed_copy = g_simulation_speed;
        pthread_mutex_unlock(&g_time_mutex);
        // Prepare the message
        // Topic: "sim/time", Payload: "timestamp speed"
        char message[256];
        sprintf(message, "sim/time %f %f", time_copy, speed_copy);
        // Prints the current time to the console; %f prints 6 decimal places.
        // Uses \r (carriage return) to overwrite the line.
        printf("\rSim Time: %0.3f, Speed: %0.1f", time_copy, speed_copy);
        fflush(stdout); // Force the console to print the line now
        // Send mesage
        zmq_send(publisher, message, strlen(message), 0);
    }
    return NULL;
}

#endif //API_INTERFACE_SL_C_TIMESERVER_H