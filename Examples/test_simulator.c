//
// Created by zth-felipe on 10-11-25.
//

#include <zmq.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#include "cJSON.h"  // Necesitaremos cJSON
#include "config.h" // Para saber el puerto


void handle_request(cJSON *json_req, cJSON *json_res) {

    cJSON *cmd_json = cJSON_GetObjectItem(json_req, "cmd");
    if (!cJSON_IsString(cmd_json)) {
        cJSON_AddStringToObject(json_res, "status", "error");
        cJSON_AddStringToObject(json_res, "msg", "El campo 'cmd' no es un string.");
        return;
    }

    char *cmd_str = cJSON_GetStringValue(cmd_json);
    printf("\n-> Comando detectado: [%s]\n", cmd_str);

    // --- Lógica de Comandos (El "Router" de la API) ---

    if (strcmp(cmd_str, "get_obc_mag") == 0) {
        // Respuesta para get_obc_mag
        cJSON_AddStringToObject(json_res, "status", "ok");
        cJSON_AddNumberToObject(json_res, "x", 0.123);
        cJSON_AddNumberToObject(json_res, "y", 0.456);
        cJSON_AddNumberToObject(json_res, "z", -0.789);

    } else if (strcmp(cmd_str, "eps_set_output") == 0) {
        // Respuesta para eps_set_output
        // (Leemos los parámetros de la solicitud)
        cJSON *channel_json = cJSON_GetObjectItem(json_req, "channel");
        cJSON *mode_json = cJSON_GetObjectItem(json_req, "mode");

        if (cJSON_IsNumber(channel_json) && cJSON_IsNumber(mode_json)) {
            printf("   ... Fijando canal %d a modo %d\n", channel_json->valueint, mode_json->valueint);
            cJSON_AddStringToObject(json_res, "status", "ok");
            cJSON_AddNumberToObject(json_res, "output_status", mode_json->valueint); // Respondemos con el estado
        } else {
            cJSON_AddStringToObject(json_res, "status", "error");
            cJSON_AddStringToObject(json_res, "msg", "Faltan parámetros 'channel' o 'mode'.");
        }

    } else if (strcmp(cmd_str, "eps_get_housekeeping") == 0) {
        // Respuesta para eps_get_housekeeping
        cJSON_AddStringToObject(json_res, "status", "ok");
        cJSON_AddNumberToObject(json_res, "vbat", 8.1);
        cJSON_AddNumberToObject(json_res, "current_in", 0.5);
        cJSON_AddNumberToObject(json_res, "current_out", 0.2);
        cJSON_AddNumberToObject(json_res, "temp", 22.0);

    } else {
        // Comando desconocido
        printf("   ... Comando DESCONOCIDO.\n");
        cJSON_AddStringToObject(json_res, "status", "error");
        cJSON_AddStringToObject(json_res, "msg", "Comando no reconocido.");
    }
}

int main(void) {
    printf("Iniciando Test Simulator (Worker REP)...\n");
    void *context = zmq_ctx_new();
    void *worker = zmq_socket(context, ZMQ_REP);

    // El worker (Simulador) se CONECTA al Backend del Proxy
    char endpoint[256];
    sprintf(endpoint, "tcp://localhost:%s", BACKEND_PORT);
    zmq_connect(worker, endpoint);
    printf("Conectado al backend del proxy en %s\n", endpoint);

    while (true) {
        // 1. Esperar una solicitud del proxy
        char buffer[1024];
        zmq_recv(worker, buffer, 1024, 0);

        // 2. Procesar la solicitud (Parsear JSON)
        cJSON *json_req = cJSON_Parse(buffer);
        if (json_req == NULL) {
            printf("Error: No se pudo parsear el JSON de solicitud.\n");
            zmq_send(worker, "{\"status\":\"error\", \"msg\":\"Invalid JSON\"}", 42, 0);
            continue;
        }

        cJSON *cmd_json = cJSON_GetObjectItem(json_req, "cmd");
        printf("\nSolicitud recibida: %s\n", cJSON_GetStringValue(cmd_json));

        // 3. Simular una respuesta (Crear JSON de respuesta)
         cJSON *json_res = cJSON_CreateObject();
        // cJSON_AddStringToObject(json_res, "status", "ok");
        // cJSON_AddNumberToObject(json_res, "x", 0.123);
        // cJSON_AddNumberToObject(json_res, "y", 0.456);
        // cJSON_AddNumberToObject(json_res, "z", -0.789);
        handle_request(json_req, json_res);

        char *response_str = cJSON_PrintUnformatted(json_res);

        // 4. Enviar respuesta de vuelta al proxy
        zmq_send(worker, response_str, strlen(response_str), 0);

        // Limpieza
        cJSON_Delete(json_req);
        cJSON_Delete(json_res);
        free(response_str);
    }

    zmq_close(worker);
    zmq_ctx_destroy(context);
    return 0;
}