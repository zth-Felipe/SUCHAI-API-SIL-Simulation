//
// Created by zth-felipe on 07-11-25.
//

#include "timeServer.h"

// --- Principal thread: Configuration ---
/**
 * This is the correct main() function.
 * Its job is to configure ZMQ, initialize the mutex
 * and launch the other two threads.
 */
int main(void)
{
    void *context = zmq_ctx_new();
    void *publisher = zmq_socket(context, ZMQ_PUB);
    char endpoint[256];
    sprintf(endpoint, "tcp://*:%s", TIME_SERVER_PORT);
    if (zmq_bind(publisher, endpoint) != 0) {
        perror("zmq_bind failed");
        return -1;
    }
    printf("Time Server (Multithreaded) publishing on port %s...\n", TIME_SERVER_PORT);
    // Initialize the Mutex
    if (pthread_mutex_init(&g_time_mutex, NULL) != 0) {
        printf("Error initializing mutex\n");
        return -1;
    }
    // Create the threads
    pthread_t sim_thread_id;
    pthread_t pub_thread_id;
    // Launch the simulation thread
    if (pthread_create(&sim_thread_id, NULL, simulation_loop, NULL) != 0) {
        perror("Error creating simulation thread");
        return -1;
    }
    // Launch the publisher thread, giving it the socket
    if (pthread_create(&pub_thread_id, NULL, publisher_loop, publisher) != 0) {
        perror("Error creating the publisher thread");
        return -1;
    }
    printf("\n=== TIME SERVER STARTED ===\n");
    printf("Available commands (type and press Enter):\n");
    printf("    speed <value>  -> Change speed (e.g., speed 2.0)\n");
    printf("    time <value>   -> Jump to a new time (e.g., time 0)\n");
    printf("    pause          -> Pause (speed 0)\n");
    printf("    resume         -> Resume (speed 1)\n");
    printf("    exit           -> Exit\n");
    printf("=============================\n\n");

    // Main Thread - Console loop.
    char buffer[256];
    while (g_running) {
        // Read a full line from the console
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
        // The line break at the end is removed if it exists
        buffer[strcspn(buffer, "\n")] = 0;
        pthread_mutex_lock(&g_time_mutex);
        // --- Command Parsing ---
        if (strncmp(buffer, "speed", 5) == 0) {
            double val;
            if (sscanf(buffer, "speed %lf", &val) == 1) {
                g_simulation_speed = val;
                printf("\n[CMD] Speed changed to %.2fx\n", val);
            }
        }
        else if (strncmp(buffer, "time", 4) == 0) {
            double val;
            if (sscanf(buffer, "time %lf", &val) == 1) {
                g_current_sim_time = val;
                printf("\n[CMD] Time set to %.2f\n", val);
            }
        }
        else if (strcmp(buffer, "pause") == 0) {
            g_simulation_speed = 0.0;
            printf("\n[CMD] Simulation PAUSED\n");
        }
        else if (strcmp(buffer, "resume") == 0) {
            g_simulation_speed = 1.0;
            printf("\n[CMD] Simulation RESUMED\n");
        }
        else if (strcmp(buffer, "exit") == 0) {
            g_running = false;
            printf("\n[CMD] Closing server...\n");
        }
        else if (strlen(buffer) > 0) {
            printf("\n[CMD] Unrecognized command: %s\n", buffer);
        }

        pthread_mutex_unlock(&g_time_mutex);
    }
    pthread_join(sim_thread_id, NULL);
    pthread_join(pub_thread_id, NULL);
    pthread_mutex_destroy(&g_time_mutex);
    zmq_close(publisher);
    zmq_ctx_destroy(context);
    return 0;
}