# Commands

## cmdAPP

Módulo de la `capa de aplicación` del software de vuelo. Su responsabilidad
principal es definir comandos de alto nivel para interactuar con los sensores 
de la computadora de abordo (OBC), específicamente para leer temperaturas, 
guardar esos datos en la memoria del satélite (telemetría) o actualizar el 
estado actual del sistema.

1. cmd_app_init(void):
Inicializa el módulo, registra los comandos disponibles en la consola del sistema
o el gestor de comandos. `Propósito:` hacer que los comandos sean ejecutables por
el operador o el planificador de tareas.

2. app_get_sensors(cmd_args_t* params):
Realiza un muestreo de datos. Lee los sensores de temperatura, empaqueta los 
datos en una estructura y los guarda en el historial de telemetría (Payload Data).
Lee los sensores físicos lm71 usando drivers de GomSpace, en simulación Llama a 
sim_obc_get_temp() para pedir la temperatura simulada al entorno Python.
t_obc es el promedio de las 2 temperaturas leidas

3. app_update_status(cmd_args_t* params)
Lee los sensores para actualizar el Estado del Sistema (System Status/Repository), 
no para guardar un histórico. Actualiza la variable global que menciona la temperatura
que existe en ese instante, usada por otros modulos para tomar decisiones.

## cmdCDH

Command & Data Handling, es el corazón la gestión del estado del satélite. 
A diferencia de cmdAPP.c que se enfoca en la carga útil (sensores), este módulo 
se encarga de la salud del sistema (OBC), los modos de operación y el envío/recepción 
de telemetría crítica (Beacons y Mensajes).

1. cmd_cdh_init(void)
Registra los comandos del sistema CDH en la consola. Habilita los comandos para cambiar
modos de operación, cancelar despliegues, actualizar el estado y manejar telemetría 
(enviar/recibir mensajes y beacons).

2. obc_set_mode(cmd_args_t* params)
Cambia el modo de operación del satélite (Safe, Normal, Deploy, etc.).
Recibe un sring ("normal","safe"), lo traduce a una constante definida en 
el schema DAT_OBC_OPMODE_NORMAL, Actualiza la variable dat_obc_opmode en el 
repositorio (dat_set_system_var).

3. obc_cancel_deploy(cmd_args_t* params)
Una medida de seguridad para salir del modo "Despliegue" (Deploying) y forzar el modo "Normal".
Solo funciona si el estado actual (dat_obc_opmode) es DAT_OBC_OPMODE_DEPLOYING.

4. obc_update_status(cmd_args_t* params)
Lee la temperatura de la propia computadora (OBC) y actualiza el repositorio de estado.
Lee hardware SPI gs_lm71, en simulación ocupa sim_obc_get_temp.

5. tm_send_msg y tm_parse_msg 
Maneja el envío y recepción de mensajes de texto simple (Strings) como telemetría.

6. tm_parse_beacon(cmd_args_t* params)
Simula la recepción de un beacon (útil para pruebas o comunicación entre satélites).
Llama a obc_read_status_basic para llenar la estructura status_data_t, llama a _hton32_buff 
(Host to Network) para asegurar que los enteros se envíen en Big-Endian, 
estándar en redes espaciales, se envia el paquete en binario

7. tm_parse_beacon(cmd_args_t* params)
Simula la recepción de un beacon (útil para pruebas o comunicación entre satélites).
Hace lo inverso al anterior: recibe bytes, convierte de Network a Host (_ntoh32_buff) 
y muestra los datos.

8. obc_read_status_basic(status_data_t *status)
Es una función "llenadora". Toma valores individuales del repositorio global (dat_get_system_var) 
y los copia en la estructura compacta status_data_t para ser enviada.

## cmdEPS
Electrical Power System, es responsable de gestionar la energía del satélite.c

1. cmd_eps_init(void)
Inicializa el driver del EPS y registra los comandos en la consola.
Si es hardware real (NANOMIND), configura la dirección I2C y el timeout.
Registra comandos clave como eps_get_hk (telemetría de salud), eps_set_heater (calefactores) 
y eps_set_output (encender/apagar líneas de energía).

2. eps_hard_reset(cmd_args_t* params)
Intenta reiniciar físicamente la placa de potencia.
En simulación llama a sim_eps_hard_reset(), si el simulador responde éxito (0), 
ejecuta obc_reset(NULL) para simular que el corte de energía reinició también la 
computadora de abordo.

3. eps_get_hk(cmd_args_t* params)
Obtiene el "Housekeeping" (HK), es decir, el estado de salud: voltaje de batería, corrientes y temperatura.
En simulación llama a sim_eps_get_hk(&eps_hk_reading).

4. eps_set_heater(cmd_args_t* params)
Enciende o apaga los calefactores de las baterías. En simulación llama a sim_eps_set_heater((uint8_t)on_off).

5. eps_set_output y eps_set_output_all
Controla los interruptores de potencia (ej. apagar la radio, apagar el ADCS).
Interoperabilidad:
- Llama a sim_eps_set_output.
- En set_output_all versión SIM, haces un bucle for para llamar al simulador 7 veces.

6. eps_update_status_vars(cmd_args_t* params)
Lee el HK del EPS y actualiza el Repositorio Global de Estado (dat_eps_vbatt, etc.).
Esta función es la que alimenta al sistema de Beacon. Si esto falla, la estación terrena 
no sabrá el voltaje de la batería.

Los comandos eps_set_vboost, eps_set_pptmode y eps_reset_wdt están protegidos 
con #ifdef NANOMIND y no tienen implementación #elif defined(SIM).

## cmdSensors
Es el encargado de la adquisición de datos de la carga útil (Payload). Su función es leer
los sensores del satélite (giroscopios, magnetómetros, sensores solares, temperaturas, etc.) 
y guardar esos datos en la memoria histórica para su posterior descarga.

1. cmd_sensors_init(void)
Registra los comandos en el sistema (sen_get_adcs, sen_get_temp, etc.).

2. sensors_get_adcs_basic(cmd_args_t* params)
Lee los sensores de actitud (ADCS): Giroscopio, Magnetómetro y Sensores Solares (Sun Sensors).
En simulación llama a sim_adcs_get_gyroscope y sim_adcs_get_magnetometer. Esto demuestra el uso de tu capa de abstracción.
Llama 6 veces a sim_adcs_get_sunsensor.

3. sensors_get_eps(cmd_args_t* params)
Lee el estado de energía (Housekeeping) y lo guarda como un punto de datos histórico.

4. sensors_get_temperatures(cmd_args_t* params)
Realiza un barrido completo de todos los sensores térmicos del satélite
(OBC, Baterías, Paneles Solares, Estructura).

5. sensors_get_status_basic 
Guarda una wfoto del estado del sistema.