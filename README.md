# SUCHAI-API-SIL-Simulation
This work aims to design and implement a standardized SIL simulation interface for the SPEL group, which is currently developing the SUCHAI 4 mission, enabling direct, robust, and reusable integration between satellite simulators and flight software.

# 1) Clona este repo y el submódulo SUCHAI
git clone --recurse-submodules https://github.com/tu-usuario/SIL-SuchAI-Wrapper.git
cd SIL-SuchAI-Wrapper

# 2) Compila SUCHAI (sin cambios)
cd suchai-flight-software-v2
mkdir build && cd build
cmake .. -DAPP=plantsat
make -j
cd ../..

# 3) Compila el wrapper SIL
mkdir build && cd build
cmake .. && make -j

# 4) Arranca los 3 procesos
## T1
python python/time_master.py
## T2
python python/kren_bridge.py
## T3
./suchai_sil


### Configuración de pruebas (diagrama)
    ┌──────────┐   TCP 8001   ┌──────────────┐   TCP 8002    ┌─────────────┐
    │  KREN    │◄────────────►│Interface SIL │◄────────────► │ SUCHAI FS   │
    └──────────┘              └──────────────┘               └─────────────┘
        ▲                             │ log file                    ▲
        └───────────────────   pytest / CUnit ──────────────────────┘

### Metricas de evaluación

| Métrica             | Objetivo | Herramienta               |
| ------------------- | -------- | ------------------------- |
| Latencia promedio   | < 5 ms   | `time.perf_counter()`     |
| Desviación temporal | < 1 ms   | Diff timestamp KREN vs FS |
| Tasa de pérdidas    | 0 %      | Contador de secuencia     |
| Cobertura de código | ≥ 90 %   | gcov + pytest-cov         |

### Prueba “mínima viable” antes de integración

    Abrir dos terminales:
    a) ./suchai_fs (puerto 8002)
    b) python kren_sim.py (puerto 8001)
    Ejecutar:
    python test_min.py send_reset

| Terminal | Comando                        |
| -------- | ------------------------------ |
| 1        | `python python/time_master.py` |
| 2        | `python python/kren_bridge.py` |
| 3        | `./build/suchai_sil`           |


### Arquitectúra:
    suchai_sil/
    ├── src/
    │   ├── sil_hal.c          // capa HAL en C
    │   ├── sil_hal.h
    │   ├── zmq_link.c         // cliente ZMQ del lado C
    │   ├── zmq_link.h
    │   └── time_sync.h        // defines de sincronismo
    ├── python/
    │   ├── kren_bridge.py     // publica sensores
    │   └── time_master.py     // master de tiempo simulado
    ├── tests/
    │   └── test_basic.py      // 1ª prueba de vida
    ├── scripts/
    │   ├── build.sh           // compila la parte C
    │   └── run_sil.sh         // levanta todo
    └── CMakeLists.txt         // build C (simple)

### Esquema actual

    ┌────────────────────────────┐
    │  time_master.py            │← publica "ahora son las 12:00"
    └─────────────▲──────────────┘
    │8003
    ▼
    ┌────────────────────────────┐
    │  kren_bridge.py            │← genera MAG, IMU, beacon
    └─────────────▲──────────────┘
    │8005
    ▼
    ┌────────────────────────────┐
    │  suchai_sil (este paso)    │← SUCHAI FS real, pero engañado
    └────────────────────────────┘
