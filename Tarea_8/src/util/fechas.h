#ifndef BIBLIOTECA_UTIL_FECHAS_H
#define BIBLIOTECA_UTIL_FECHAS_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

typedef struct Fecha {
    int anio;
    int mes;
    int dia;
} Fecha;

typedef struct FechaHora {
    Fecha fecha;
    int hora;
    int minuto;
    int segundo;
} FechaHora;

bool fecha_es_valida(Fecha fecha);
bool fecha_parsear(const char *texto, Fecha *fecha, Error *error);
void fecha_formatear(Fecha fecha, char *buffer, size_t tam);
int fecha_comparar(Fecha a, Fecha b);
Fecha fecha_sumar_dias(Fecha fecha, int dias);
int fecha_diferencia_dias(Fecha posterior, Fecha anterior);
Fecha fecha_hoy(void);
void fecha_hora_ahora(FechaHora *fh);
void fecha_hora_formatear(FechaHora fh, char *buffer, size_t tam);
bool fecha_hora_parsear(const char *texto, FechaHora *fh, Error *error);

#endif
