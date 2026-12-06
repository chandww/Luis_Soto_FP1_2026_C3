#ifndef BIBLIOTECA_DOMINIO_HISTORIAL_H
#define BIBLIOTECA_DOMINIO_HISTORIAL_H

#include <stdbool.h>

#include "util/error.h"
#include "util/fechas.h"
#include "util/memoria.h"

typedef enum TipoEvento {
    EVENTO_ALTA = 0,
    EVENTO_MODIFICACION = 1,
    EVENTO_BAJA = 2,
    EVENTO_PRESTAMO = 3,
    EVENTO_DEVOLUCION = 4
} TipoEvento;

typedef enum EntidadEvento {
    ENTIDAD_LIBRO = 0,
    ENTIDAD_ESTUDIANTE = 1,
    ENTIDAD_EMPLEADO = 2,
    ENTIDAD_PRESTAMO = 3
} EntidadEvento;

typedef struct EventoHistorial {
    int id;
    FechaHora timestamp;
    TipoEvento tipo;
    EntidadEvento entidad;
    int entidad_id;
    int empleado_id;
    char descripcion[257];
} EventoHistorial;

typedef struct HistorialRepo {
    Vector eventos;
    int siguiente_id;
} HistorialRepo;

bool historial_repo_inicializar(HistorialRepo *repo, Error *error);
void historial_repo_liberar(HistorialRepo *repo);
EventoHistorial *historial_repo_agregar(HistorialRepo *repo, Error *error);
EventoHistorial *historial_repo_agregar_evento(HistorialRepo *repo, TipoEvento tipo,
                                               EntidadEvento entidad, int entidad_id,
                                               int empleado_id, const char *descripcion,
                                               Error *error);
EventoHistorial *historial_repo_buscar_id(HistorialRepo *repo, int id);
const char *historial_tipo_texto(TipoEvento tipo);
const char *historial_entidad_texto(EntidadEvento entidad);
bool historial_tipo_parsear(const char *texto, TipoEvento *tipo);
bool historial_entidad_parsear(const char *texto, EntidadEvento *entidad);
void historial_copiar(EventoHistorial *destino, const EventoHistorial *origen);

#endif
