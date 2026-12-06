#ifndef BIBLIOTECA_PERSISTENCIA_ARCHIVO_H
#define BIBLIOTECA_PERSISTENCIA_ARCHIVO_H

#include <stdbool.h>
#include <stddef.h>

#include "util/error.h"

bool archivo_existe(const char *ruta);
bool directorio_existe(const char *ruta);
bool directorio_crear(const char *ruta, Error *error);
bool archivo_leer_texto(const char *ruta, size_t limite, char **salida, Error *error);
bool archivo_escribir_atomico(const char *ruta, const char *contenido, Error *error);
bool archivo_copiar(const char *origen, const char *destino, Error *error);
bool archivo_renombrar(const char *origen, const char *destino, Error *error);
bool archivo_eliminar(const char *ruta);
void ruta_unir(char *destino, size_t tam, const char *directorio, const char *nombre);
bool ruta_por_defecto(char *destino, size_t tam, Error *error);
void marca_tiempo_archivo(char *destino, size_t tam);

#endif
