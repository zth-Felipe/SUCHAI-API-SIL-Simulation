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
 */
#include "drivers-sim/sim_time.h"
#ifdef NANOMIND
#include "drivers_nanomind.h"
#endif
#ifdef SIM
#include "drivers-sim/interface.h"
#endif
#include "app/system/config.h"
#include "app/system/cmdAPP.h"
#include "app/system/cmdCDH.h"
#include "app/system/cmdEPS.h"
#include "app/system/cmdSampler.h"
#include "app/system/cmdSensors.h"
#include "app/system/taskHousekeeping.h"
#include "app/system/taskSampler.h"
#include "suchai/config.h"
#include "suchai/log_utils.h"
#include "suchai/mainFS.h"
#include "suchai/osThread.h"
#include "suchai/taskInit.h"

static char *tag = "app_main";

/**
 * Initialize libcsp interfaces and routing
 */
int setup_libcsp_interfaces(void)
{
    /* Init communications */
    LOGI(tag, "Add CSP interfaces and routes...");

#ifdef NANOMIND
    /* Init csp i2c interface with address 1 and 400 kHz clock */
    LOGI(tag, "csp_i2c_init...");
    sch_a3200_init_twi0(GS_AVR_I2C_MULTIMASTER, SCH_COMM_NODE, 400000);
    int t_ok = csp_i2c_init(SCH_COMM_NODE, 0, 400000);
    if(t_ok != CSP_ERR_NONE) LOGE(tag, "\tcsp_i2c_init failed!");

    /**
     * Setting route table
     * Build with options: --enable-if-i2c --with-rtable cidr
     *  csp_rtable_load("8/2 I2C 5");
     *  csp_rtable_load("0/0 I2C");
     */
    csp_rtable_set(8, 2, &csp_if_i2c, SCH_TRX_ADDRESS); // Traffic to GND (8-15) via I2C node TRX
    csp_route_set(CSP_DEFAULT_ROUTE, &csp_if_i2c, CSP_NODE_MAC); // All traffic to I2C using node as i2c address
#else
    csp_add_zmq_iface(SCH_COMM_NODE);
#endif
    LOGI(tag, "Route table");
    csp_route_print_table();
    LOGI(tag, "Interfaces");
    csp_route_print_interfaces();

    return 0;
}

/**
 * App specific pre-initialization routines
 * This function is called by taskInit at the beginning
 *
 * @param params taskInit params
 */
void initAppPreHook(void *params)
{
    LOGI(tag, "initAppPreHook");
#if defined(NANOMIND)
    on_init_task(params);
#endif
}

/**
 * App specific initialization routines
 * This function is called by taskInit at the end
 *
 * @param params taskInit params
 */
void initAppHook(void *params)
{
    LOGI(tag, "initAppHook");

#if defined(NANOMIND)
    /** Log reset cause */
    gs_sys_reset_cause_t reset_cause;
    gs_sys_log_causes(NULL, &reset_cause, NULL);
    gs_sys_clear_reset_cause();
    dat_set_system_var(dat_obc_last_reset, (int)reset_cause);
#elif defined(SIM)
    iface_open();
    iface_time_init(iface_get_context());
#endif
    /** Include app commands */
    cmd_app_init();
    cmd_cdh_init();
    cmd_eps_init();
    cmd_sampler_init();
    cmd_sensors_init();

    /** Initialize custom CSP interfaces */
#if SCH_COMM_ENABLE
    setup_libcsp_interfaces();
#endif

    /** Init app tasks */
    int t_ok = osCreateTask(taskHousekeeping, "housekeeping", SCH_TASK_DEF_STACK, NULL, 2, NULL);
    if(t_ok != 0) LOGE(tag, "Task housekeeping not created!");
    t_ok = osCreateTask(taskSampler, "sampler", SCH_TASK_DEF_STACK, NULL, 2, NULL);
    if(t_ok != 0) LOGE(tag, "Task sampler not created!");
}

int main(void)
{
    /** Low level initializations */
    on_reset();

    /** Call framework main, shouldn't return */
    suchai_main();

    LOGE(tag, "suchai_main exit!");
}
