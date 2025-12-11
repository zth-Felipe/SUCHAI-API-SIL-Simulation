    Comando (cmd),
    Solicitud (Request) del Software de Vuelo,
    Respuesta (Reply) de la API (desde Simulador),
    Descripción (Basada en PDF )
1. EPS (Power System)
    a. obc_get_temp,
    "{""cmd"": ""obc_get_temp"", ""device"": 1, ""address"": 0}",
    "{""status"": ""ok"", ""temp"": 25.5}",
    Obtiene el valor del sensor de temperatura del OBC. 

    b. eps_get_housekeeping,
    "{""cmd"": ""eps_get_housekeeping"", ""device"": 2, ""address"": 0}",
    "{""status"": ""ok"", ""vbat"": 8.1, ""current_in"": 0.5, ""current_out"": 0.2, ""temp"": 22.0}",
    Pide datos de housekeeping al EPS (voltaje de batería, corrientes, temp).
    
    c. eps_set_output,
    "{""cmd"": ""eps_set_output"", ""device"": 2, ""address"": 1, ""channel"": 1, ""mode"": 1}",
    "{""status"": ""ok"", ""output_status"": 1}",
    Pide al EPS que encienda/apague un canal (Modo 0=off, 1=on). Responde con el estado.
    
    d. eps_set_heater,
    "{""cmd"": ""eps_set_heater"", ""device"": 2, ""address"": 2, ""mode"": 1}",
    "{""status"": ""ok"", ""heater_status"": 1}",
    Enciende/apaga los calentadores de la batería (Modo 0=off, 1=on).

    e. eps_hard_reset,
    "{""cmd"": ""eps_hard_reset"", ""device"": 2, ""address"": 3}",
    "{""status"": ""ok""}",
    Informa al EPS un comando de hard reset. 
    
2. ADCS (Attitude Control)
    f. get_obc_mag,
    "{""cmd"": ""get_obc_mag"", ""device"": 3, ""address"": 0}",
    "{""status"": ""ok"", ""x"": 0.123, ""y"": 0.456, ""z"": -0.789}",
    Obtiene los valores del sensor magnético (magnetómetro). 
    
    g. get_obc_omega,
    "{""cmd"": ""get_obc_omega"", ""device"": 3, ""address"": 1}",
    "{""status"": ""ok"", ""x"": 0.01, ""y"": -0.02, ""z"": 0.03}",
    Obtiene los valores del giroscopio. 
    
    h. sun_get_adcs,
    "{""cmd"": ""sun_get_adcs"", ""device"": 3, ""address"": 2, ""channel"": 4}",
    "{""status"": ""ok"", ""value"": 1234}",
    Obtiene el valor de un canal específico del sensor solar (canales 0-5). 
    
    i. adcs_set_duty,
    "{""cmd"": ""adcs_set_duty"", ""device"": 3, ""address"": 3, ""channel"": 1, ""value"": 50}",
    "{""status"": ""ok"", ""status_set"": 50}",
    Fija el valor (duty cycle) de un magnetorquer. 
    
3. Payloads (Camera)
    j. cam_set_size,
    "{""cmd"": ""cam_set_size"", ""device"": 4, ""address"": 0, ""size"": 1}",
    "{""status"": ""ok""}",
    Fija el tamaño de la imagen (ej. 0=1024x1024, 1=128x128).
    
    k. cam_take_image,
    "{""cmd"": ""cam_get_image"", ""device"": 4, ""address"": 1}",
    "{""status"": ""ok"", ""path"": ""/tmp/img_123.jpg""}",
    Pide la ruta de la imagen.
    
4. Error (Standar)
    l. Error Genérico,
    "{""status"": ""error"", ""msg"": ""Comando desconocido""}",
    El cmd enviado no existe en el Simulador.
    
    m. Error de Parámetros,
    "{""status"": ""error"", ""msg"": ""Parámetro 'channel' inválido""}",
    Faltan parámetros o están fuera de rango.
    
    n. Timeout del Simulador,
    "{""status"": ""error"", ""msg"": ""Simulator timeout""}",
    (Generado por la API) El simulador no respondió a tiempo (RNF-REL-002).
    
5. Time Service
    o. get_sim_time,
    "{""cmd"": ""get_sim_time""}",
    "{""status"": ""ok"", ""timestamp"": 12345.67, ""sim_speed"": 1.0}",
    Obtiene la hora actual del simulador (vía REQ/REP).
    
    p. set_sim_time,
    "{""cmd"": ""set_sim_time"", ""new_time"": 98765.43}",
    "{""status"": ""ok""}",
    Fija una nueva hora en el TimeManager del simulador.
