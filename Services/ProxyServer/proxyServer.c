//
// Created by zth-felipe on 10-11-25.
//

#include <zmq.h>
#include <stdio.h>
#include "config.h" // Incluimos nuestros puertos

/**
 * This is the Proxy (Intermediary) executable.
 * It acts as a high speed bridge.
 */
int main(void) {
    void *context = zmq_ctx_new();

    // --- Frontend ---
    // The side that listens to customers (Flight Software)
    // Use ZMQ_ROUTER to accept multiple REQ connections.
    void *frontend = zmq_socket(context, ZMQ_ROUTER);
    char front_endpoint[256];
    sprintf(front_endpoint, "tcp://*:%s", FRONTEND_PORT);
    if (zmq_bind(frontend, front_endpoint) != 0) {
        perror("Frontend zmq_bind falló");
        return -1;
    }

    // --- Backend ---
    // The side that talks to the workers (The Simulator)
    // Use ZMQ_DEALER to distribute work to REP workers.
    void *backend = zmq_socket(context, ZMQ_DEALER);
    char back_endpoint[256];
    sprintf(back_endpoint, "tcp://*:%s", BACKEND_PORT);
    if (zmq_bind(backend, back_endpoint) != 0) {
        perror("Backend zmq_bind failed");
        return -1;
    }
    printf("Proxy started. Frontend (ROUTER) in port %s. Backend (DEALER) in port %s.\n",
           FRONTEND_PORT, BACKEND_PORT);

    // Start the ZMQ proxy device.
    // This feature locks the thread and handles all traffic
    // between the frontend and the backend automatically.
    zmq_proxy(frontend, backend, NULL);

    zmq_close(frontend);
    zmq_close(backend);
    zmq_ctx_destroy(context);
    return 0;
}