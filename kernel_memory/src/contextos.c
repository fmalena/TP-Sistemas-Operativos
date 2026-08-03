#include "contextos.h"
#include "kernel_memory.h"
#include "estructuras.h"
#include <commons/collections/dictionary.h>

t_dictionary* tabla_contextos;
pthread_mutex_t mutex_tabla_contextos = PTHREAD_MUTEX_INITIALIZER;

t_contexto* crear_contexto() {
    t_contexto* contexto = malloc(sizeof(t_contexto));
    memset(&contexto->registros, 0, sizeof(t_registros)); // inicializa todo en 0
    contexto->tabla_segmentos = list_create();
    return contexto;
}

t_registros* solicitud_contexto(int pid, t_list** tabla_out)
{
    char pid_str[20];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso* proceso = dictionary_get(procesos, pid_str);
    if (proceso == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        *tabla_out = NULL;
        return NULL;
    }

    t_registros* copia = malloc(sizeof(t_registros));
    memset(copia, 0, sizeof(t_registros));
    memcpy(copia,&(proceso->contexto->registros),sizeof(t_registros));

    // Copiar la tabla de segmentos
    t_list* tabla_copia = list_create();
    for (int i = 0; i < list_size(proceso->contexto->tabla_segmentos); i++) {
        t_segmento* seg_original = list_get(proceso->contexto->tabla_segmentos, i);
        t_segmento* seg_copia    = malloc(sizeof(t_segmento));
        memset(seg_copia, 0, sizeof(t_segmento));
        memcpy(seg_copia, seg_original, sizeof(t_segmento));
        list_add(tabla_copia, seg_copia);
    }
    *tabla_out = tabla_copia;

    pthread_mutex_unlock(&mutex_procesos);
    return copia;
}

void actualizar_contexto(int pid, t_registros* registros_nuevos, t_log* logger) {
    char pid_str[20];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
        t_proceso* proceso = dictionary_get(procesos, pid_str);
    if (proceso != NULL) {
        memcpy(&proceso->contexto->registros, registros_nuevos, sizeof(t_registros));
        log_debug(logger, "Contexto actualizado - PID: %d", pid);
    } else {
        log_debug(logger, "Intento de actualizar PID %d, pero no existe. Paquete descartado.", pid);
    }
    pthread_mutex_unlock(&mutex_procesos);
}