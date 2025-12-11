#ifndef CONFIG_H
#define CONFIG_H

// Port for the Flight Software (Client) to connect
#define FRONTEND_PORT "8000"

// Port for the Simulator (Worker) to connect
#define BACKEND_PORT "9000"

// Port for the TimeService (PUB)
#define TIME_SERVER_PORT "5558"

// --- Time Server Configuration ---

// Frecuency Hz at wich the time is published
#define PUBLISH_RATE_HZ 10

// Ticks rate of the simulation
// 100 actualization per second
#define SIM_TICK_RATE_HZ 100

// thread sleep per tick
// 1000 * 1000 /  PUBLISH_RATE_HZ = 10 ms or 10 us
#define SIM_SLEEP_USEC ((1000 * 1000) / SIM_TICK_RATE_HZ)

// --- End Time Server Configuration ---

#endif // CONFIG_H