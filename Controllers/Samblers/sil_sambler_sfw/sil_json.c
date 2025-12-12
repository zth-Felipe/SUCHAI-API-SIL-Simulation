//
// Created by zth-felipe on 21-11-25.
// Messaging Abstraction Layer, in this library will hide
// cJSON, snprintf and strcmp from help developers.
// sys_id: Subsystem to which the message is directed.
// cmd_id: Specific action to execute
//


#include "sil_json.h"
#include "../Include/Lib/cJSON.h"


// --- Request ---

void* sil_payload_create()
{
    return (void*)cJSON_CreateObject();
}

void sil_payload_add_int(void* payload, const char* key, int value)
{
    if (payload) cJSON_AddNumberToObject((cJSON*)payload, key, value);
}

void sil_payload_add_double(void* payload, const char* key, double value)
{
    if (payload) cJSON_AddNumberToObject((cJSON*)payload, key, value);
}

void sil_payload_add_string(void* payload, const char* key, const char* value)
{
    if (payload) cJSON_AddStringToObject((cJSON*)payload, key, value);
}

char* sil_create_request(int sys_id, int cmd_id, void* payload)
{
    cJSON* request_sambling = cJSON_CreateObject();
    cJSON_AddNumberToObject(request_sambling, "id", sys_id);
    cJSON_AddNumberToObject(request_sambling, "cmd", cmd_id);
    if (payload){
        cJSON_AddItemToObject(request_sambling, "payload", (cJSON*)payload);
    }
    // Print a String (Unformatted save bytes)
    char* out = cJSON_PrintUnformatted(request_sambling);
    // Release the memory of the JSON tree (including the attached payload)
    cJSON_Delete(request_sambling);
    return out; // The user MUST BE do free(out)
}

// --- Reading ---

int sil_check_status(const char* json_str)
{
    if (!json_str){
        return -1;
    }
    cJSON* root = cJSON_Parse(json_str);
    if (!root){
        return -1;
    }
    int status = 0;
    cJSON* st_item = cJSON_GetObjectItem(root, "status");
    if (cJSON_IsNumber(st_item)){
        status = st_item->valueint;
    }
    cJSON_Delete(root);
    return status;
}

int sil_get_data_int(const char* json_str, const char* key, int* out_val)
{
    if (!json_str){
        return 0;
    }
    cJSON* root = cJSON_Parse(json_str);
    if (!root){
        return 0;
    }
    int found = 0;
    cJSON* data = cJSON_GetObjectItem(root, "data");
    if (data){
        cJSON* item = cJSON_GetObjectItem(data, key);
        if (cJSON_IsNumber(item)) {
            *out_val = item->valueint;
            found = 1;
        }
    }
    cJSON_Delete(root);
    return found;
}

int sil_get_data_double(const char* json_str, const char* key, double* out_val)
{
    if (!json_str) {
        return 0;
    }
    cJSON* root = cJSON_Parse(json_str);
    if (!root) {
        return 0;
    }
    int found = 0;
    cJSON* data = cJSON_GetObjectItem(root, "data");
    if (data) {
        cJSON* item = cJSON_GetObjectItem(data, key);
        if (cJSON_IsNumber(item)) {
            *out_val = item->valuedouble;
            found = 1;
        }
    }
    cJSON_Delete(root);
    return found;
}

int sil_get_data_string(const char* json_str, const char* key, char* out_buffer, size_t max_len)
{
    if (!json_str || !out_buffer || max_len == 0) return 0;
    cJSON* root = cJSON_Parse(json_str);
    if (!root) return 0;
    int found = 0;
    cJSON* data = cJSON_GetObjectItem(root, "data");
    if (data) {
        cJSON* item = cJSON_GetObjectItem(data, key);

        // If existed, is a String and not NULL
        if (cJSON_IsString(item) && (item->valuestring != NULL)) {
            // Copi in a max_len - 1
            strncpy(out_buffer, item->valuestring, max_len - 1);
            // End in null
            out_buffer[max_len - 1] = '\0';
            found = 1;
        }
    }
    cJSON_Delete(root);
    return found;
}

int sil_validate_schema(const char* json_str, const char** required_keys, int num_keys)
{
    if (json_str == NULL) return -1;
    cJSON* root = cJSON_Parse(json_str);
    if (root == NULL) return -1;
    cJSON* status_item = cJSON_GetObjectItem(root, "status");
    if (!cJSON_IsNumber(status_item) || status_item->valueint != 1) {
        cJSON_Delete(root);
        return 0;
    }
    if (num_keys == 0) {
        cJSON_Delete(root);
        return 1;
    }
    cJSON* data = cJSON_GetObjectItem(root, "data");
    if (!cJSON_IsObject(data)) {
        cJSON_Delete(root);
        return 0;
    }
    for (int i = 0; i < num_keys; i++) {
        if (!cJSON_HasObjectItem(data, required_keys[i])) {
            printf("[SIL JSON] Falta clave requerida: %s\n", required_keys[i]);
            cJSON_Delete(root);
            return 0;
        }
    }
    cJSON_Delete(root);
    return 1;
}