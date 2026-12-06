#include "memoria.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct Bloque {
    void *puntero;
    size_t tam;
    struct Bloque *siguiente;
} Bloque;

static Bloque *bloques = NULL;
static size_t total_bloques = 0;

static bool trackear(void *puntero, size_t tam) {
    Bloque *nuevo = (Bloque *)malloc(sizeof(Bloque));
    if (nuevo == NULL) {
        return false;
    }
    nuevo->puntero = puntero;
    nuevo->tam = tam;
    nuevo->siguiente = bloques;
    bloques = nuevo;
    total_bloques++;
    return true;
}

static bool actualizar(uintptr_t anterior, void *nuevo, size_t tam) {
    Bloque *actual = bloques;
    while (actual != NULL) {
        if ((uintptr_t)actual->puntero == anterior) {
            actual->puntero = nuevo;
            actual->tam = tam;
            return true;
        }
        actual = actual->siguiente;
    }
    return false;
}

static bool destrackear(uintptr_t puntero) {
    Bloque **enlace = &bloques;
    while (*enlace != NULL) {
        if ((uintptr_t)(*enlace)->puntero == puntero) {
            Bloque *victima = *enlace;
            *enlace = victima->siguiente;
            free(victima);
            if (total_bloques > 0) {
                total_bloques--;
            }
            return true;
        }
        enlace = &(*enlace)->siguiente;
    }
    return false;
}

void *mem_reservar(size_t bytes, Error *error) {
    if (bytes == 0) {
        bytes = 1;
    }
    void *bloque = malloc(bytes);
    if (bloque == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo reservar memoria", NULL);
        return NULL;
    }
    if (!trackear(bloque, bytes)) {
        free(bloque);
        error_definir(error, ERR_MEMORIA, "No se pudo registrar el bloque de memoria", NULL);
        return NULL;
    }
    return bloque;
}

void *mem_reasignar(void *bloque, size_t bytes, Error *error) {
    if (bloque == NULL) {
        return mem_reservar(bytes, error);
    }
    if (bytes == 0) {
        bytes = 1;
    }
    uintptr_t anterior = (uintptr_t)bloque;
    void *nuevo = realloc(bloque, bytes);
    if (nuevo == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo ampliar la memoria", NULL);
        return NULL;
    }
    if (!actualizar(anterior, nuevo, bytes)) {
        if (!trackear(nuevo, bytes)) {
            (void)destrackear(anterior);
            free(nuevo);
            error_definir(error, ERR_MEMORIA, "No se pudo registrar el bloque reasignado", NULL);
            return NULL;
        }
    }
    return nuevo;
}

void mem_liberar(void *bloque) {
    if (bloque == NULL) {
        return;
    }
    (void)destrackear((uintptr_t)bloque);
    free(bloque);
}

size_t mem_bloques_activos(void) {
    return total_bloques;
}

void mem_informe(FILE *salida) {
    if (salida == NULL) {
        return;
    }
    fprintf(salida, "Bloques de memoria activos: %zu\n", total_bloques);
    for (Bloque *actual = bloques; actual != NULL; actual = actual->siguiente) {
        fprintf(salida, "  bloque %p, %zu bytes\n", actual->puntero, actual->tam);
    }
}

bool vector_inicializar(Vector *vector, size_t tam_elemento, Error *error) {
    if (vector == NULL || tam_elemento == 0) {
        error_definir(error, ERR_INTERNO, "Vector invalido", NULL);
        return false;
    }
    vector->datos = NULL;
    vector->longitud = 0;
    vector->capacidad = 0;
    vector->tam_elemento = tam_elemento;
    return true;
}

void vector_liberar(Vector *vector) {
    if (vector == NULL) {
        return;
    }
    mem_liberar(vector->datos);
    vector->datos = NULL;
    vector->longitud = 0;
    vector->capacidad = 0;
}

void *vector_agregar(Vector *vector, Error *error) {
    if (vector == NULL || vector->tam_elemento == 0) {
        error_definir(error, ERR_INTERNO, "Vector invalido", NULL);
        return NULL;
    }
    if (vector->longitud == vector->capacidad) {
        size_t nueva = vector->capacidad == 0 ? 8 : vector->capacidad * 2;
        if (nueva < vector->capacidad || nueva > (size_t)-1 / vector->tam_elemento) {
            error_definir(error, ERR_MEMORIA, "Desbordamiento de capacidad", NULL);
            return NULL;
        }
        void *nuevos = mem_reasignar(vector->datos, nueva * vector->tam_elemento, error);
        if (nuevos == NULL) {
            return NULL;
        }
        vector->datos = nuevos;
        vector->capacidad = nueva;
    }
    void *destino = (char *)vector->datos + vector->longitud * vector->tam_elemento;
    memset(destino, 0, vector->tam_elemento);
    vector->longitud++;
    return destino;
}

void *vector_obtener(Vector *vector, size_t indice) {
    if (vector == NULL || indice >= vector->longitud) {
        return NULL;
    }
    return (char *)vector->datos + indice * vector->tam_elemento;
}

const void *vector_obtener_const(const Vector *vector, size_t indice) {
    if (vector == NULL || indice >= vector->longitud) {
        return NULL;
    }
    return (const char *)vector->datos + indice * vector->tam_elemento;
}

bool vector_eliminar(Vector *vector, size_t indice) {
    if (vector == NULL || indice >= vector->longitud) {
        return false;
    }
    char *base = (char *)vector->datos;
    if (indice + 1 < vector->longitud) {
        memmove(base + indice * vector->tam_elemento,
                base + (indice + 1) * vector->tam_elemento,
                (vector->longitud - indice - 1) * vector->tam_elemento);
    }
    vector->longitud--;
    if (vector->longitud < vector->capacidad) {
        memset(base + vector->longitud * vector->tam_elemento, 0, vector->tam_elemento);
    }
    return true;
}

void vector_limpiar(Vector *vector) {
    if (vector == NULL) {
        return;
    }
    vector->longitud = 0;
}
