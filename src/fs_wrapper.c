/*
 * fs_wrapper.c (Flight Software Wrapper en C)
 * Modificado para manejar correctamente el mensaje de 4 partes del FS
 * y reenviar la parte 4 como payload a HoneySat.
 */

#include <zmq.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

// --- Variables de Estado (sin cambios) ---
unsigned char honeysat_id[256];
size_t honeysat_id_size = 0;
unsigned char fs_id[256];
size_t fs_id_size = 0;
// --- NUEVO: Variable para guardar el delimitador anómalo del FS ---
unsigned char fs_anomalous_delim[256];
size_t fs_anomalous_delim_size = 0;


// --- Funciones Auxiliares (sin cambios excepto forward_message y send_error) ---
int compare_identity(unsigned char* id1, size_t size1, unsigned char* id2, size_t size2) {
    if (size1 != size2) return 0;
    if (size1 == 0) return 0;
    return (memcmp(id1, id2, size1) == 0);
}
void store_identity(unsigned char* dest_id, size_t* dest_size, unsigned char* src_id, size_t src_size) {
    if (src_size > 255) src_size = 255;
    memcpy(dest_id, src_id, src_size);
    *dest_size = src_size;
}
void print_hex(const char* prefix, unsigned char* data, size_t size) {
    printf("%s [ ", prefix);
    for (size_t i = 0; i < size; ++i) {
        printf("%02X ", data[i]);
    }
    printf("] (%zu bytes)\n", size);
}
// --- Modificado: forward_message ahora SÓLO usa delim_msg y payload_msg ---
// Ya no intenta adivinar cuál es cuál aquí. La lógica principal lo decidirá.
void forward_message(void* socket, unsigned char* dest_id, size_t dest_id_size,
                     zmq_msg_t* delim_msg, zmq_msg_t* payload_msg) {

    zmq_send(socket, dest_id, dest_id_size, ZMQ_SNDMORE);
    zmq_send(socket, zmq_msg_data(delim_msg), zmq_msg_size(delim_msg), ZMQ_SNDMORE);
    zmq_send(socket, zmq_msg_data(payload_msg), zmq_msg_size(payload_msg), 0);
}
// --- Modificado: send_error_to_fs usa el delimitador ANÓMALO guardado si es el caso ---
void send_error_to_fs(void* socket, const char* error_msg) {
    if (fs_id_size == 0) {
        printf("Error en send_error_to_fs: fs_id no conocido.\n");
        return;
    }
    // Si guardamos un delimitador anómalo, lo usamos. Si no, usamos uno vacío por defecto.
    unsigned char* delim_to_send = fs_anomalous_delim_size > 0 ? fs_anomalous_delim : (unsigned char*)"";
    size_t delim_to_send_size = fs_anomalous_delim_size > 0 ? fs_anomalous_delim_size : 0;

    printf("DEBUG: Enviando error a FS. Usando delimitador de tamaño %zu\n", delim_to_send_size);

    zmq_send(socket, fs_id, fs_id_size, ZMQ_SNDMORE);
    zmq_send(socket, delim_to_send, delim_to_send_size, ZMQ_SNDMORE);
    zmq_send(socket, error_msg, strlen(error_msg), 0);
}

// --- Programa Principal ---
int main(void) {
    const char* router_port = "tcp://*:5556";
    void* context = zmq_ctx_new();
    void* socket = zmq_socket(context, ZMQ_ROUTER);

    printf("Iniciando FS Wrapper (ZMQ_ROUTER) para Comandos en C...\n");
    if (zmq_bind(socket, router_port) != 0) {
        printf("Error: No se pudo enlazar el socket. %s\n", zmq_strerror(errno));
        zmq_close(socket); zmq_ctx_term(context); return -1;
    }
    printf("ROUTER escuchando en %s\n", router_port);

    while (1) {
        printf("\n--- Esperando Mensaje ---\n");

        #define MAX_MSG_PARTS 10
        zmq_msg_t received_parts[MAX_MSG_PARTS];
        int received_count = 0;
        int64_t more_flag = 1;

        // Bucle para recibir todas las partes
        while (more_flag && received_count < MAX_MSG_PARTS) {
            zmq_msg_init(&received_parts[received_count]);
            if (zmq_msg_recv(&received_parts[received_count], socket, 0) == -1) {
                printf("Error al recibir parte %d: %s\n", received_count + 1, zmq_strerror(errno));
                for (int i = 0; i <= received_count; ++i) zmq_msg_close(&received_parts[i]);
                goto next_message;
            }
            char part_label[20];
            snprintf(part_label, sizeof(part_label), "Recv Parte %d:", received_count + 1);
            print_hex(part_label, zmq_msg_data(&received_parts[received_count]), zmq_msg_size(&received_parts[received_count]));
            more_flag = zmq_msg_more(&received_parts[received_count]);
            received_count++;
        }
         printf("--- Mensaje Completo Recibido (%d partes) ---\n", received_count);

        // --- Validación Mínima ---
        if (received_count < 1) { // Necesitamos al menos la ID
            printf("Error: Mensaje sin partes recibido. Ignorando.\n");
            continue;
        }

        // --- Extraer ID ---
        zmq_msg_t* identity_msg = &received_parts[0];
        unsigned char* client_id_data = zmq_msg_data(identity_msg);
        size_t client_id_size = zmq_msg_size(identity_msg);

        // --- LÓGICA DE ENRUTAMIENTO ADAPTADA ---

        // Punteros para las partes relevantes (inicializados a NULL)
        zmq_msg_t* delim_msg_ptr = NULL;
        zmq_msg_t* payload_msg_ptr = NULL;
        int is_fs_4part_ping = 0; // Flag para el caso especial

        // Determinar si es HoneySat o FS
        int is_from_honeysat = compare_identity(client_id_data, client_id_size, honeysat_id, honeysat_id_size);

        if (is_from_honeysat) {
             // Es una RESPUESTA de HoneySat (asumimos 3 partes: ID, Delim, Payload)
             if (received_count >= 3) {
                 delim_msg_ptr = &received_parts[1];
                 payload_msg_ptr = &received_parts[2];
             } else {
                 printf("Error: Respuesta de HoneySat con menos de 3 partes (%d). Ignorando.\n", received_count);
                 goto cleanup; // Saltar al final para limpiar mensajes
             }
        } else {
             // Es una SOLICITUD del Flight Software
             store_identity(fs_id, &fs_id_size, client_id_data, client_id_size); // Store FS ID

             // Caso Especial: Mensaje de 4 partes del FS con ping vacío en la 3ra
             if (received_count == 4 && zmq_msg_size(&received_parts[2]) == 0) {
                 printf("INFO: Detectado mensaje de 4 partes del FS con ping.\n");
                 is_fs_4part_ping = 1;
                 delim_msg_ptr = &received_parts[1]; // Parte 2 es el delimitador anómalo
                 payload_msg_ptr = &received_parts[3]; // Parte 4 es el payload real
                 // Guardamos el delimitador anómalo para usarlo en la respuesta
                 store_identity(fs_anomalous_delim, &fs_anomalous_delim_size,
                                zmq_msg_data(delim_msg_ptr), zmq_msg_size(delim_msg_ptr));
             }
             // Caso Normal: Mensaje de 3 partes del FS (ID, Delim Vacío, Payload)
             else if (received_count >= 3) {
                 printf("INFO: Detectado mensaje de %d partes del FS (tratando como 3 partes).\n", received_count);
                 delim_msg_ptr = &received_parts[1]; // Parte 2 es el delimitador
                 payload_msg_ptr = &received_parts[2]; // Parte 3 es el payload
                 // Si es un mensaje normal, no guardamos delimitador anómalo
                 fs_anomalous_delim_size = 0;
             } else {
                 printf("Error: Solicitud de FS con menos de 3 partes (%d). Ignorando.\n", received_count);
                 // No podemos responder error si no tenemos delimitador
                 goto cleanup;
             }
        }

        // --- Ahora que sabemos qué partes usar, ejecutamos la lógica ---

        if (payload_msg_ptr == NULL || delim_msg_ptr == NULL) {
             printf("Error interno: Punteros de mensaje nulos. Ignorando.\n");
             goto cleanup;
        }

        size_t payload_size = zmq_msg_size(payload_msg_ptr);
        unsigned char* payload_data = zmq_msg_data(payload_msg_ptr);

        // 1. ¿Es HoneySat anunciando que está listo?
        if (!is_from_honeysat && payload_size == 12 && memcmp(payload_data, "HONEYSAT_RDY", 12) == 0) {
            // Este caso ahora es manejado por la lógica del FS, pero lo dejamos por si acaso
             store_identity(honeysat_id, &honeysat_id_size, client_id_data, client_id_size);
             printf("[Wrapper-C] Simulación HoneySat conectada (ID stored)\n");

        // 2. ¿Es una RESPUESTA de HoneySat?
        } else if (is_from_honeysat) {
            if (fs_id_size > 0) {
                printf("[Wrapper-C] HoneySat -> FS (Respuesta)\n");
                forward_message(socket, fs_id, fs_id_size, delim_msg_ptr, payload_msg_ptr);
            } else {
                printf("[Wrapper-C] Advertencia: HoneySat envió respuesta, pero FS ID no conocida.\n");
            }
        // 3. Es una SOLICITUD del Flight Software
        } else {
             // ¡IMPORTANTE! Ya no respondemos al ping aquí. Solo procesamos el payload real.
            if (payload_size == 0 && !is_fs_4part_ping) { // Solicitud vacía REAL (3 partes)
                 printf("[Wrapper-C] FS envió una solicitud vacía (3 partes). Respondiendo error.\n");
                 send_error_to_fs(socket, "ERR_EMPTY_3PART");
            } else if (payload_size > 0){ // Solicitud real con payload (sea de 3 o 4 partes)
                if (honeysat_id_size > 0) {
                    printf("[Wrapper-C] FS -> HoneySat (Solicitud Real)\n");
                    forward_message(socket, honeysat_id, honeysat_id_size, delim_msg_ptr, payload_msg_ptr);
                } else {
                    printf("[Wrapper-C] Advertencia: FS envió solicitud, pero HoneySat no está conectado.\n");
                    send_error_to_fs(socket, "ERROR_SIM_NOT_READY");
                }
            } else if (is_fs_4part_ping && payload_size == 0) {
                 // Este caso es si el mensaje de 4 partes tenía un payload real vacío en la parte 4
                 printf("[Wrapper-C] FS envió 4 partes pero payload real (P4) vacío. Respondiendo error.\n");
                 send_error_to_fs(socket, "ERR_EMPTY_4PART_REAL");
            }
        }

    cleanup:
        // Limpiar todos los mensajes recibidos en este ciclo
        for (int i = 0; i < received_count; ++i) {
            zmq_msg_close(&received_parts[i]);
        }

    next_message:; // Etiqueta para saltar aquí en caso de error de recepción
    } // Fin while(1)

    printf("\n[Wrapper-C] Cerrando socket ROUTER.\n");
    zmq_close(socket);
    zmq_ctx_term(context);
    return 0;
}