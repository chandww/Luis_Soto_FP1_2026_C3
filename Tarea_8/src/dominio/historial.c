#include "historial.h"

#include <string.h>

#include "util/texto.h"

bool historial_repo_inicializar(HistorialRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de historial nulo", NULL);
        return false;
    }
    repo->siguiente_id = 1;
    return vector_inicializar(&repo->eventos, sizeof(EventoHistorial), error);
}

void historial_repo_liberar(HistorialRepo *repo) {
    if (repo != NULL) {
        vector_liberar(&repo->eventos);
    }
}

EventoHistorial *historial_repo_agregar(HistorialRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de historial nulo", NULL);
        return NULL;
    }
    return (EventoHistorial *)vector_agregar(&repo->eventos, error);
}

EventoHistorial *historial_repo_agregar_evento(HistorialRepo *repo, TipoEvento tipo,
                                               EntidadEvento entidad, int entidad_id,
                                               int empleado_id, const char *descripcion,
                                               Error *error) {
    EventoHistorial *evento = historial_repo_agregar(repo, error);
    if (evento == NULL) {
        return NULL;
    }
    evento->id = repo->siguiente_id++;
    fecha_hora_ahora(&evento->timestamp);
    evento->tipo = tipo;
    evento->entidad = entidad;
    evento->entidad_id = entidad_id;
    evento->empleado_id = empleado_id;
    texto_copiar(evento->descripcion, sizeof(evento->descripcion), descripcion == NULL ? "" : descripcion);
    return evento;
}

EventoHistorial *historial_repo_buscar_id(HistorialRepo *repo, int id) {
    if (repo == NULL || id <= 0) {
        return NULL;
    }
    for (size_t i = 0; i < repo->eventos.longitud; i++) {
        EventoHistorial *e = (EventoHistorial *)vector_obtener(&repo->eventos, i);
        if (e != NULL && e->id == id) {
            return e;
        }
    }
    return NULL;
}

const char *historial_tipo_texto(TipoEvento tipo) {
    switch (tipo) {
        case EVENTO_ALTA: return "ALTA";
        case EVENTO_MODIFICACION: return "MODIFICACION";
        case EVENTO_BAJA: return "BAJA";
        case EVENTO_PRESTAMO: return "PRESTAMO";
        case EVENTO_DEVOLUCION: return "DEVOLUCION";
        default: return "DESCONOCIDO";
    }
}

const char *historial_entidad_texto(EntidadEvento entidad) {
    switch (entidad) {
        case ENTIDAD_LIBRO: return "LIBRO";
        case ENTIDAD_ESTUDIANTE: return "ESTUDIANTE";
        case ENTIDAD_EMPLEADO: return "EMPLEADO";
        case ENTIDAD_PRESTAMO: return "PRESTAMO";
        default: return "DESCONOCIDO";
    }
}

bool historial_tipo_parsear(const char *texto, TipoEvento *tipo) {
    if (texto == NULL || tipo == NULL) return false;
    if (strcmp(texto, "ALTA") == 0) { *tipo = EVENTO_ALTA; return true; }
    if (strcmp(texto, "MODIFICACION") == 0) { *tipo = EVENTO_MODIFICACION; return true; }
    if (strcmp(texto, "BAJA") == 0) { *tipo = EVENTO_BAJA; return true; }
    if (strcmp(texto, "PRESTAMO") == 0) { *tipo = EVENTO_PRESTAMO; return true; }
    if (strcmp(texto, "DEVOLUCION") == 0) { *tipo = EVENTO_DEVOLUCION; return true; }
    return false;
}

bool historial_entidad_parsear(const char *texto, EntidadEvento *entidad) {
    if (texto == NULL || entidad == NULL) return false;
    if (strcmp(texto, "LIBRO") == 0) { *entidad = ENTIDAD_LIBRO; return true; }
    if (strcmp(texto, "ESTUDIANTE") == 0) { *entidad = ENTIDAD_ESTUDIANTE; return true; }
    if (strcmp(texto, "EMPLEADO") == 0) { *entidad = ENTIDAD_EMPLEADO; return true; }
    if (strcmp(texto, "PRESTAMO") == 0) { *entidad = ENTIDAD_PRESTAMO; return true; }
    return false;
}

void historial_copiar(EventoHistorial *destino, const EventoHistorial *origen) {
    if (destino != NULL && origen != NULL) {
        *destino = *origen;
    }
}
