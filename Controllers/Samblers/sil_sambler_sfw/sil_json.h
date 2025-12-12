//
// Created by zth-felipe on 20-11-25.
//

#ifndef SUCHAI_4_FS_SIL_INTERFACE_SIL_JSON_H
#define SUCHAI_4_FS_SIL_INTERFACE_SIL_JSON_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct cJSON cJSON;

// --- Creation of Command (REQUEST) ---

/**
 * Inicializate in an empty payload.
 * @return Pointer to the payload object.
 */
void* sil_payload_create();

/**
 * Add an integer to the payload.
 * @param payload Variable designated to the payload.
 * @param key String of the key name.
 * @param value Variable or Integer to add.
 * Example: sil_payload_add_int(p, "channel", 1);
 */
void sil_payload_add_int(void* payload, const char* key, int value);

/**
 * Add a flotant to the payload.
 * @param payload Variable designated to the payload.
 * @param key String of the key name.
 * @param value Variable or Double to add.
 * Example: sil_payload_add_double(p, "torque", 0.5);
 */
void sil_payload_add_double(void* payload, const char* key, double value);

/**
 * Add a String to the payload.
 * @param payload Variable designated to the payload.
 * @param key String of the key name.
 * @param value Variable or String to add.
 */
void sil_payload_add_string(void* payload, const char* key, const char* value);

/**
 * Generates the final JSON string to send via ZMQ.
 * Struct: {"id": sys_id, "cmd": cmd_id, "payload": {...}}.
 * @param sys_id Integer of the simulator system
 * @param cmd_id Integer of the simulator command system
 * @param payload In
 * @return String char* (MUST BE RELEASED with free()).
 */
char* sil_create_request(int sys_id, int cmd_id, void* payload);

// --- Response Processing (REPLY) ---

/**
 * Stop the received string and check the "status" field.
 * @param json_str String recibed for ZMQ.
 * @return 1 if status==1 (OK), 0 si status==0 (Error), -1 if parsing error.
 */
int sil_check_status(const char* json_str);

/**
 * Extracts an integer from the "data" of the response.
 * @param json_str String recibed.
 * @param key Key to search
 * @param out_val Pointer where to save the value.
 * @return 1 if found, 0 if not.
 */
int sil_get_data_int(const char* json_str, const char* key, int* out_val);


/**
 * Extracts a double from the "data" of the response.
 * @param json_str String recibed.
 * @param key Key to search
 * @param out_val Pointer where to save the value.
 * @return
 */
int sil_get_data_double(const char* json_str, const char* key, double* out_val);


/**
 * Extracts a string from the "data" object and copies it to a secure buffer.
 * @param json_str The JSON String recibed
 * @param key The key to search
 * @param out_buffer The destination buffer where the text will be copied.
 * @param max_len The maximum buffer size (to avoid overflows).
 * @return 1 if found and is a valid string, 0 if not.
 */
int sil_get_data_string(const char* json_str, const char* key, char* out_buffer, size_t max_len);

/**
 * Validates that the JSON response is successful and contains ALL required keys in 'data'.
 * @param json_str The String JSON recibed
 * @param required_keys Array of Strings with the names of the variables
 * @param num_keys Number of keys in the array
 * @return 1 if valid, 0 if any key or status is missing!=1, -1 and parsing error.
 */
int sil_validate_schema(const char* json_str, const char** required_keys, int num_keys);

#endif //SUCHAI_4_FS_SIL_INTERFACE_SIL_JSON_H