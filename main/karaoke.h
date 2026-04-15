#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Motor karaoke: muestra la letra de "Coqueta" de Grupo Frontera
 * letra por letra, con animación de carita cantando.
 */

// Tarea principal FreeRTOS
void karaoke_task(void *pvParam);

// Dibuja la carita animada en la zona derecha (cols 96-127)
// frame: 0=boca cerrada, 1=semi, 2=abierta, 3=semi
void face_draw(int mood, int tick) ;
