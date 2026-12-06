#ifndef BIBLIOTECA_DOMINIO_PRESTAMO_H
#define BIBLIOTECA_DOMINIO_PRESTAMO_H

#include <stdbool.h>

#include "util/error.h"
#include "util/fechas.h"
#include "util/memoria.h"

typedef enum EstadoPrestamo {
    PRESTAMO_ACTIVO = 0,
    PRESTAMO_DEVUELTO = 1
} EstadoPrestamo;

typedef struct Prestamo {
    int id;
    int libro_id;
    int estudiante_id;
    int empleado_prestamo_id;
    Fecha fecha_prestamo;
    Fecha fecha_limite;
    EstadoPrestamo estado;
    Fecha fecha_devolucion;
    int empleado_devolucion_id;
    bool es_tardia;
} Prestamo;

typedef struct PrestamoRepo {
    Vector prestamos;
    int siguiente_id;
} PrestamoRepo;

bool prestamo_repo_inicializar(PrestamoRepo *repo, Error *error);
void prestamo_repo_liberar(PrestamoRepo *repo);
Prestamo *prestamo_repo_agregar(PrestamoRepo *repo, Error *error);
Prestamo *prestamo_repo_buscar_id(PrestamoRepo *repo, int id);
int prestamo_contar_activos_por_libro(const PrestamoRepo *repo, int libro_id);
int prestamo_contar_activos_por_estudiante(const PrestamoRepo *repo, int estudiante_id);
bool prestamo_existe_activo(const PrestamoRepo *repo, int libro_id, int estudiante_id);
void prestamo_copiar(Prestamo *destino, const Prestamo *origen);

#endif
