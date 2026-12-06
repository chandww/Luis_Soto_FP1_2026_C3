#ifndef BIBLIOTECA_UTIL_MEMORIA_H
#define BIBLIOTECA_UTIL_MEMORIA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "error.h"

typedef struct Vector {
    void *datos;
    size_t longitud;
    size_t capacidad;
    size_t tam_elemento;
} Vector;

void *mem_reservar(size_t bytes, Error *error);
void *mem_reasignar(void *bloque, size_t bytes, Error *error);
void mem_liberar(void *bloque);
size_t mem_bloques_activos(void);
void mem_informe(FILE *salida);

bool vector_inicializar(Vector *vector, size_t tam_elemento, Error *error);
void vector_liberar(Vector *vector);
void *vector_agregar(Vector *vector, Error *error);
void *vector_obtener(Vector *vector, size_t indice);
const void *vector_obtener_const(const Vector *vector, size_t indice);
bool vector_eliminar(Vector *vector, size_t indice);
void vector_limpiar(Vector *vector);

#endif
