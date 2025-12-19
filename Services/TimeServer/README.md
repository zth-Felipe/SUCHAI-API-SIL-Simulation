# Documentación: Servidor de Tiempo (Time Server)
### 1. Resumen
El *time_server* (Servidor de Tiempo) es un microservicio fundamental de la arquitectura.  Su único propósito es simular y publicar el tiempo transcurrido de la simulación para que cualquier otro módulo (como el Software de Vuelo o el Simulador) pueda suscribirse a él.

Utiliza un patrón *PUB/SUB* de *ZMQ* para esta transmisión.

### 2. Arquitectura (Diseño Multi-hilo)
El *time_server* utiliza un diseño de dos hilos (PThreads) para desacoplar la simulación del tiempo de la publicación de los datos.

Esto es crucial:

- Si la simulación (que puede correr a 100 Hz o 1000 Hz) estuviera en el mismo hilo que la publicación (ej. 10 Hz), la simulación se "congelaría" 10 veces por segundo (durante el sleep de la publicación).

- Si la publicación estuviera en el mismo hilo, se vería forzada a publicar a una tasa muy alta (1000 Hz), saturando la red.

La solución implementada utiliza dos hilos y un mutex para la comunicación segura:

- Hilo 1: Hilo de Simulación (simulation_loop): "El Motor". 
  - Corre a una frecuencia muy alta (ej. SIM_TICK_RATE_HZ = 100 Hz).
  - Su única responsabilidad es avanzar la variable global g_current_sim_time basándose en g_simulation_speed.

- Hilo 2: Hilo Publicador (publisher_loop): "El Altavoz".

  - Corre a una frecuencia más baja (ej. PUBLISH_RATE_HZ = 10 Hz).
  - Su única responsabilidad es leer periódicamente el valor de g_current_sim_time y publicarlo por ZMQ.

- Mutex (g_time_mutex): "El Candado".
  - Es un mecanismo de bloqueo que asegura que solo un hilo a la vez pueda leer o escribir las variables globales (g_current_sim_time y g_simulation_speed).
  - Esto previene condiciones de carrera (race conditions), donde un hilo podría leer una variable mientras el otro la está escribiendo, resultando en datos corruptos.

### 3. Flujo de Código Detallado
#### *main()* (Hilo Principal)
El hilo principal actúa como un configurador:
1. Inicia el contexto ZMQ.
2. Crea un socket ZMQ_PUB.
3. Se enlaza (zmq_bind) al puerto TIME_SERVER_PORT.
4. Inicializa el pthread_mutex_init(&g_time_mutex, ...).
5. Lanza los dos hilos usando pthread_create():
   1. pthread_create(&sim_thread_id, ..., simulation_loop, ...)
   2. pthread_create(&pub_thread_id, ..., publisher_loop, (void*)publisher) (Pasa el socket al hilo publicador).
   3. Se duerme con pthread_join(), esperando a que los hilos terminen (ahora mismo en el diseño nunca ocurre).

#### *simulation_loop()* (Hilo del Motor)
Propiedades de un reloj: 
- Su tick (fidelidad): frecuencia Hz en la que se mueve por segundo.
- Su velocidad (rapidez): avanza X segundos por segundo real.

Es un bucle infinito (while (true)) que:
1. Bloquea el mutex: pthread_mutex_lock(&g_time_mutex);.
2. Calcula el avance: avance = (g_simulation_speed * 1.0) / SIM_TICK_RATE_HZ;.
3. Actualiza el tiempo: g_current_sim_time += avance;.
4. Desbloquea el mutex: pthread_mutex_unlock(&g_time_mutex);.
5. Duerme por un corto período: usleep(SIM_SLEEP_USEC); (ej. 10,000 $\mu$s para 100 Hz). 

#### *publisher_loop()* (Hilo del Altavoz)
Es un bucle infinito (while (true)) que:
1. Duerme durante el intervalo de publicación: usleep((1000*1000) / PUBLISH_RATE_HZ); (ej. 100,000 $\mu$s para 10 Hz).
2. Bloquea el mutex: pthread_mutex_lock(&g_time_mutex);.
3. Copia los datos globales en variables locales.
    ```c
    time_copy = g_current_sim_time;
    speed_copy = g_simulation_speed;
    ```
4. Desbloquea el mutex: pthread_mutex_unlock(&g_time_mutex);. (Nota: Es vital desbloquear el mutex antes de hacer operaciones lentas como sprintf o zmq_send, para no bloquear al Hilo de Simulación).
5. Formatea el mensaje: sprintf(message, "sim/time %f %f", ...);.
6. Envía el mensaje por ZMQ: zmq_send(publisher, ...);.

### 4. Protocolo de API (ZMQ)
- Patrón: ZMQ_PUB (Publicador)
- Puerto: TIME_SERVER_PORT (definido en Include/config.h, en este caso: "5558")
- Tópico: "sim/time"
- Payload (Cuerpo del Mensaje): Un string que contiene dos números flotantes (double) separados por un espacio: el timestamp actual y la velocidad actual.
- Formato del Mensaje: "sim/time %f %f"
- Ejemplo de mensaje enviado por la red:
    ```
    sim/time 12345.678900 1.000000
    ```

### 5. Configuración
- Estas constantes se definen en Include/config.h:
- TIME_SERVER_PORT: El puerto TCP en el que publicará el servidor (ej. "5558").
- PUBLISH_RATE_HZ: Con qué frecuencia (en Hertz) se enviarán los mensajes ZMQ.
- SIM_TICK_RATE_HZ: Con qué frecuencia (en Hertz) se recalculará el tiempo internamente.
- SIM_SLEEP_USEC: (Calculado automáticamente) El tiempo en microsegundos que duerme el hilo de simulación en cada ciclo.

### 6. Compilación y Ejecución
- Compilación (desde la carpeta build):
    ```bash
    cmake ..
    make
    ```
- Ejecución (desde la carpeta build):
    ```bash
    ./time_server
    ```