#ifndef SEGMENTOS_H
#define SEGMENTOS_H
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <stdint.h>
#include <stdbool.h>
#include "kernel_memory.h"
#include "estructuras.h"

int crear_segmento(int pid, int id_segmento, uint32_t tamano,t_log* logger,t_kernel_memory* km);
int eliminar_segmento(int pid, int id_segmento, t_log* logger);

#endif 