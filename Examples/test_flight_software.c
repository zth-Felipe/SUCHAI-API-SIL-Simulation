//
// Created by zth-felipe on 10-11-25.
//

#include <zmq.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "cJSON.h"  // Necesitaremos cJSON
#include "config.h" // Para saber los puertos

int main(void) {
    printf("Iniciando Test Flight Software (Cliente REQ/SUB)...\n");
    void *context = zmq_ctx_new();

    // --- Socket 1: Suscriptor de Tiempo ---
    void *sub_socket = zmq_socket(context, ZMQ_SUB);
    char time_endpoint[256];
    sprintf(time_endpoint, "tcp://localhost:%s", TIME_SERVER_PORT);
    zmq_connect(sub_socket, time_endpoint);
    zmq_setsockopt(sub_socket, ZMQ_SUBSCRIBE, "sim/time", 8);
    printf("Suscrito al TimeServer en %s\n", time_endpoint);

    // --- Socket 2: Cliente de Comandos ---
    void *req_socket = zmq_socket(context, ZMQ_REQ);
    char proxy_endpoint[256];
    sprintf(proxy_endpoint, "tcp://localhost:%s", FRONTEND_PORT);
    zmq_connect(req_socket, proxy_endpoint);
    printf("Conectado al Frontend del Proxy en %s\n", proxy_endpoint);

    // (En un programa real, el SUB correría en su propio hilo)
    // Por ahora, solo enviaremos un comando y luego escucharemos el tiempo

    // 1. Preparar una solicitud (Crear JSON)
    cJSON *json_req = cJSON_CreateObject();
    cJSON_AddStringToObject(json_req, "cmd", "get_obc_mag");
    cJSON_AddStringToObject(json_req, "device", "0x03");

    char *request_str = cJSON_PrintUnformatted(json_req);
    while (1) {
        printf("\nEnviando comando: %s\n", request_str);

        // 2. Enviar solicitud al proxy
        zmq_send(req_socket, request_str, strlen(request_str), 0);

        // 3. Esperar respuesta del proxy
        char buffer[1024];
        zmq_recv(req_socket, buffer, 1024, 0);
        printf("Respuesta recibida: %s\n", buffer);
    }
    // Limpieza
    cJSON_Delete(json_req);
    free(request_str);
    zmq_close(req_socket);

    // 4. Ahora solo escucha el tiempo (para probar)
    printf("\n--- Escuchando el tiempo ---\n");
    while(1) {
        char topic[256] = {0};
        char payload[256] = {0};
        zmq_recv(sub_socket, topic, 255, 0); // Recibe Tópico
        zmq_recv(sub_socket, payload, 255, 0); // Recibe Payload
        printf("\r[%s] -> [%s]", topic, payload);
        fflush(stdout);
        usleep(100000); // No saturar
    }

    zmq_close(sub_socket);
    zmq_ctx_destroy(context);
    return 0;
}