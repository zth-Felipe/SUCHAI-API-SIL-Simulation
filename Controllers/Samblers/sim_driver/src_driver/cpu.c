/*
 * Copyright 2025 SUCHAI Flight Software v2 project and contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 *
 * /---------------------SIL-INTERFACE------------------------------/
 * This driver is realized for the SIL-Interface Simulation, oriented for
 * the time sync in this app for the rest of architecture simulated.
 *
 *
 */


#include "app/drivers/cpu.h"
#include <pthread.h>

#include "drivers_sim/include/drivers-sim/sim_time.h"

static int s_using_sim_clock = -1;

int64_t cpu_get_unixtime(void)
{
    if (iface_is_time_server_connected()) {
        double sim_time = iface_get_sim_time();
        if (s_using_sim_clock != 1) {
            printf("[CPU] Sincronizado con TimeServer. Usando reloj simulado.\n");
            s_using_sim_clock = 1;
        }
        return (int64_t)sim_time;
    }
    else {
        if (s_using_sim_clock != 0) {
            printf("[CPU] TimeServer no detectado. Usando reloj local (Fallback).\n");
            s_using_sim_clock = 0;
        }
        return (int64_t)time(NULL);
    }
}

int cpu_set_unixtime(int64_t time)
{
    return 0;
}

int __attribute__((weak)) cpu_debug(int arg)
{
    printf("CPU DEBUG %d\r\n", arg);
    return 1;
}

int __attribute__((weak)) cpu_reset_wdt(int arg)
{
    return 0;
}

void __attribute__((weak)) cpu_reboot(int arg)
{
    switch (arg) {
        case 0:
            exit(0);
            break;
        case 1:
            system("sudo reboot");
            break;
        default:
            exit(0);
            break;
    }
}