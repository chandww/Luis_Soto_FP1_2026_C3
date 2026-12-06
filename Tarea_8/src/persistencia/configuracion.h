#ifndef BIBLIOTECA_PERSISTENCIA_CONFIGURACION_H
#define BIBLIOTECA_PERSISTENCIA_CONFIGURACION_H

#include <stdbool.h>

#include "util/error.h"

typedef struct Configuracion {
    int dias_prestamo;
    int max_prestamos_estudiante;
    char tema[16];
    char utf8[16];
    bool respaldo_automatico;
} Configuracion;

void configuracion_por_defecto(Configuracion *config);
bool configuracion_validar(const Configuracion *config, Error *error);
bool configuracion_cargar(const char *ruta, Configuracion *config, Error *error);
bool configuracion_guardar(const char *ruta, const Configuracion *config, Error *error);

#endif
