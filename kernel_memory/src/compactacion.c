#include "compactacion.h"
#include "kernel_memory.h"
#include "estructuras.h"
#include "huecos.h"
#include "memory_stick.h"
#include "conexiones.h"
#include "segmentos.h"

void Avisar_Compactacion_Ks(t_kernel_memory* km, t_log* logger,uint32_t tamano,int pid, int id_segmento) {
    log_debug(logger, "## Solicitando compactación al Kernel Scheduler");
    t_paquete* aviso = crear_paquete(INICIAR_COMPACTACION, crear_buffer());
    agregar_a_paquete(aviso, &pid, sizeof(int));
    agregar_a_paquete(aviso, &id_segmento, sizeof(int));
    agregar_a_paquete(aviso, &tamano, sizeof(uint32_t));
    enviar_paquete(aviso, km->socket_kernel_scheduler, logger);
    eliminar_paquete(aviso);
}
bool ordenar_por_base_global(void* a, void* b) {
    t_segmento* seg_a = (t_segmento*)a;
    t_segmento* seg_b = (t_segmento*)b;

    return seg_a->base_global < seg_b->base_global;
}

    t_list* obtener_lista_temp_ord(t_list* lista_segmentos_temp, t_log* logger) {
  
    pthread_mutex_lock(&mutex_procesos);
    t_list* lista_procesos = dictionary_elements(procesos); 
    pthread_mutex_unlock(&mutex_procesos);

    for (int i = 0; i < list_size(lista_procesos); i++) {
        t_proceso* proceso = list_get(lista_procesos, i);
        
        t_list* tabla_seg = proceso->contexto->tabla_segmentos;

        for (int j = 0; j < list_size(tabla_seg); j++) {
            t_segmento* seg = list_get(tabla_seg, j);

            if (!seg->en_swap) {
                list_add(lista_segmentos_temp, seg);
            }
        }
    }
    list_destroy(lista_procesos);

    if (list_size(lista_segmentos_temp) > 1) {
        list_sort(lista_segmentos_temp, ordenar_por_base_global);
    }

    return lista_segmentos_temp;
}

int iniciar_compactacion(t_log* logger,t_kernel_memory* km,int pid, int id_segmento, uint32_t tamano) {
    
    t_list* lista_ordenada = obtener_lista_temp_ord(list_create(), logger);

    uint32_t proxima_base_libre = 0;

    for (int i = 0; i < list_size(lista_ordenada); i++) {
        t_segmento* seg = list_get(lista_ordenada, i);
        uint32_t tamano_segmento = (seg->limite_global - seg->base_global) + 1;

        if (seg->base_global == proxima_base_libre) {
            proxima_base_libre = seg->limite_global + 1;
            continue; 
        }

        uint32_t base_vieja = seg->base_global;

        t_list* frag_lectura = calcular_dir_local_ms(base_vieja, tamano_segmento, logger);
        void* contenido_temporal = enviar_fragmentos_lectura(frag_lectura, tamano_segmento, logger,km);
        list_destroy_and_destroy_elements(frag_lectura, free);

        if (contenido_temporal == NULL) {
            log_error(logger, "[COMPACTACIÓN] Error al leer el contenido del Segmento ID %d", seg->id_segmento);
            list_destroy(lista_ordenada); 
            return -1;
        }

        seg->base_global = proxima_base_libre;
        seg->limite_global = proxima_base_libre + (tamano_segmento - 1);

        t_list* frag_escritura = calcular_dir_local_ms(seg->base_global, tamano_segmento, logger);
        enviar_fragmentos_escritura(frag_escritura, contenido_temporal, logger,km);
        list_destroy_and_destroy_elements(frag_escritura, free);

        free(contenido_temporal);
        proxima_base_libre = seg->limite_global + 1;
    }
    
    vaciar_lista_de_huecos(logger);

    uint32_t tamano_gran_hueco = memoria_total - proxima_base_libre;

    if (tamano_gran_hueco > 0) {
        log_debug(logger, "[COMPACTACIÓN] Creando el gran hueco libre. Base: %u | Tamaño: %u bytes",proxima_base_libre, tamano_gran_hueco);
                 
        agregar_hueco_libre(proxima_base_libre, tamano_gran_hueco);
    } else {
        log_warning(logger, "[COMPACTACIÓN] La memoria está 100%% llena. No quedó espacio libre para un hueco.");
    }

    list_destroy(lista_ordenada);
    crear_segmento(pid, id_segmento,tamano,logger,km);

    return 1;
}
