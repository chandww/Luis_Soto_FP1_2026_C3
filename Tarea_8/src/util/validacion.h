#ifndef BIBLIOTECA_UTIL_VALIDACION_H
#define BIBLIOTECA_UTIL_VALIDACION_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

bool validar_campo(const char *texto, size_t maximo, const char *campo, Error *error);
bool validar_isbn(const char *isbn, Error *error);
bool validar_correo(const char *correo, Error *error);
bool validar_telefono(const char *telefono, Error *error);
bool validar_entero_rango(int valor, int minimo, int maximo, const char *campo, Error *error);

#endif
