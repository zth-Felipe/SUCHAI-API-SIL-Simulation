//
// Created by felipesolis on 09-12-25.
//

/*
 * sil_orchestrator.c
 * Lanzador de procesos para el entorno SIL (Software-in-the-Loop)
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

// Global variables, save son PIDS
pid_t pid_time = 0;
pid_t pid_proxy = 0;

// Forced end process
void handle_sigint(int sig) {
    printf("\n[Orchestrator] Recibed Ctrl+C. Close process...\n");

    if (pid_proxy > 0) {
        printf("[Orchestrator] Kill Proxy Server (PID %d)...\n", pid_proxy);
        kill(pid_proxy, SIGTERM);
    }

    if (pid_time > 0) {
        printf("[Orchestrator] Kill Time Server (PID %d)...\n", pid_time);
        kill(pid_time, SIGTERM);
    }

    // Wait to en process
    wait(NULL);
    wait(NULL);
    printf("[Orchestrator] All ended.\n");
    exit(0);
}

int main(void) {
    // Registramos el manejador de señales
    signal(SIGINT, handle_sigint);

    printf("--- START SIL ORCHESTRATOR (C) ---\n");

    // -------------------------------------------------
    // 1. LAUNCH TIME SERVER
    // -------------------------------------------------
    pid_time = fork();

    if (pid_time < 0) {
        perror("Error fork for TimeServer");
        exit(1);
    }

    if (pid_time == 0) {
        // --- SON PROCESS (Time Server) ---
        // execl Replace this process with the new executable
        // Argument: route, name_argv0, (char*)NULL
        printf("[Orchestrator] Running ./build/time_server...\n");
        execl("./time_server", "time_server", (char*)NULL);

        // If execl returns, there was an error (it did not find the file)
        perror("[Error] time_server could not be executed");
        exit(1);
    }

    // --- PARENT PROCESS ---
    // Wait to ensure that the TimeServer lifts ZMQ
    sleep(1);

    // -------------------------------------------------
    // 2. LAUNCH PROXY SERVER
    // -------------------------------------------------
    pid_proxy = fork();

    if (pid_proxy < 0) {
        perror("Error haciendo fork para ProxyServer");
        handle_sigint(SIGINT);
    }

    if (pid_proxy == 0) {
        // --- SON PROCESS (Proxy Server) ---
        printf("[Orchestrator] Running ./build/proxy_server...\n");
        execl("./proxy_server", "proxy_server", (char*)NULL);

        perror("[Error] proxy_server could not be executed");
        exit(1);
    }

    // -------------------------------------------------
    // 3. MAIN LOOP
    // -------------------------------------------------
    printf("[Orchestrator] Services running (PIDs: Time=%d, Proxy=%d).\n", pid_time, pid_proxy);
    printf("[Orchestrator] Press Ctrl+C to stop everything.\n");

    // Wait until one of the children finishes
    int status;
    pid_t ended_pid = wait(&status);

    if (ended_pid == pid_time) {
        printf("[Orchestrator] Alert: Time Server closed unexpectedly.\n");
    } else if (ended_pid == pid_proxy) {
        printf("[Orchestrator] Alert: Proxy Server closed unexpectedly.\n");
    }

    // If one dies, the other is killed and they get out
    handle_sigint(SIGINT);

    return 0;
}