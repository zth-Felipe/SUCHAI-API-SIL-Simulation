import time
import zmq
import struct
import threading
from datetime import datetime

#sim_lock = threading.Lock()
#sim_time = 0.0                                # segundos simulados

# --- CONFIGURACIÓN DE TIEMPO ---
sim_lock = threading.Lock()
# [MODIFICACIÓN CLAVE]: Inicializar sim_time con el timestamp UNIX actual.
# Esto garantiza que la fecha sea válida (2025-10-23...) en lugar de 1970.
sim_time = time.time() # segundos simulados

# ID y Comandos (para compatibilidad con cpu.c)
SIM_TIME_ID = 0x05
SIM_TIME_ADDR_GET = 0x01
SIM_TIME_ADDR_SET = 0x00

# RELOJ SIMULADO (avanza 1:1 con tiempo real)
def clock_thread():
    """Avanza el tiempo simulado cada segundo real."""
    global sim_time
    print("[Clock] Reloj 1:1 iniciado. Base: {datetime.fromtimestamp(sim_time).strftime('%Y-%m-%d %H:%M:%S')}")
    while True:
        time.sleep(1.0)                       # 1 segundo REAL
        with sim_lock:
            sim_time += 1.0                   # 1 segundo SIMULADO
            print(f"[clock] sim_time = {int(sim_time)}")


# SERVIDOR ZMQ (Worker DEALER - Se conecta al Router)
def server_thread():
    """Maneja los comandos GET_TIME y SET_TIME desde el Router."""
    global sim_time
    ctx = zmq.Context()
    # ZMQ_REP -> ZMQ_DEALER
    sock = ctx.socket(zmq.REP)
    # Conectar al ROUTER en el puerto 5555
    try:
        sock.bind("tcp://127.0.0.1:5555")
        print("[Time Server] Conexión REP establecida en tcp://127.0.0.1:5555.")
    except zmq.error.ZMQError as e:
        print(f"[Time Server] ERROR: No se pudo enlazar el puerto 5555. Asegúrate de que ./suchai_sil NO esté corriendo. ({e})")
        return

    # La variable dummy pasa a ser importante, para saber qué tipo de solicitud es.
    # "_" -> "msg"
    while True:
        msg = sock.recv()

        # Filtros básicos de comandos (no necesitamos filtros de Router/Worker)
        if len(msg) < 2:
            sock.send(b'ERROR_LEN') # REP debe responder
            continue

        # El mensaje entrante es: [ID_SUBSISTEMA, ID_COMANDO, DATA]
        subsystem_id = msg[0]
        command_id = msg[1]

        reply = b'ERROR_ID'

        if subsystem_id == SIM_TIME_ID:
            if command_id == SIM_TIME_ADDR_SET:
                if len(msg) >= 10:
                    new_t = struct.unpack('<d', msg[2:])[0]
                    with sim_lock:
                        sim_time = new_t
                    print(f"[Time Server] time SET to {int(new_t)}")
                    reply = struct.pack('<i', 0)  # int 0 para éxito
                else:
                    reply = b'ERROR_DATA'

            elif command_id == SIM_TIME_ADDR_GET:
                with sim_lock:
                    t = sim_time                          # Copia el timestamp actual
                #print(f"[Time Server] GET_TIME recibido. Respondiendo: {int(t)}")
                reply = struct.pack('<d', t)      # double (8 bytes)
            else:
                reply = b'ERROR_CMD'
        else:
            reply = b'ERROR_ID'

        # Enviamos la respuesta de vuelta al CPU (REQ)
        sock.send(reply)

# 3. HILO PUBLICADOR (Transmite el tiempo continuamente)
def publisher_thread(pub_address="tcp://*:5558"):
    """
    Toma el sim_time global y publicarlo continuamente al TimeManager.
    """
    global sim_time
    ctx = zmq.Context()
    pub_sock = ctx.socket(zmq.PUB)
    pub_sock.bind(pub_address)
    print(f"[Time PUB] Publicando pulso de tiempo en {pub_address}")

    # Frecuencia de envío del pulso (100ms)
    PUBLISH_PERIOD = 0.1

    while True:
        ti = time.time()

        with sim_lock:
            current_sim_seconds = sim_time # Toma el valor del hilo de reloj

        # PUBLICACIÓN: Envía el timestamp como double (8 bytes)
        pub_sock.send(struct.pack('<d', current_sim_seconds))

        # Mantiene la frecuencia
        dt = PUBLISH_PERIOD - (time.time() - ti)
        time.sleep(dt if dt > 0 else 0)

# ARRANCA AMBOS HILOS
if __name__ == "__main__":
    # INICIAMOS EL HILO DEL RELOJ INTERNO (avanza el sim_time)
    threading.Thread(target=clock_thread, daemon=True).start()

    # INICIAMOS EL HILO PUBLICADOR (lee sim_time y lo transmite a 5558)
    threading.Thread(target=publisher_thread, daemon=True).start()

    # EL HILO PRINCIPAL SE CONVIERTE EN EL SERVIDOR DE COMANDOS (REP en 5555)
    server_thread()
