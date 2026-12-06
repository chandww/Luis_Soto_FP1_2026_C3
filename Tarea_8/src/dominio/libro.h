#ifndef BIBLIOTECA_DOMINIO_LIBRO_H
#define BIBLIOTECA_DOMINIO_LIBRO_H

#include <stdbool.h>

#include "util/error.h"
#include "util/memoria.h"

typedef struct Libro {
    int id;
    char isbn[14];
    char titulo[201];
    char autor[121];
    char editorial[121];
    int anio;
    char categoria[61];
    int cantidad_total;
    int cantidad_disponible;
    bool eliminado;
} Libro;

typedef struct LibroRepo {
    Vector libros;
    int siguiente_id;
} LibroRepo;

bool libro_repo_inicializar(LibroRepo *repo, Error *error);
void libro_repo_liberar(LibroRepo *repo);
Libro *libro_repo_agregar(LibroRepo *repo, Error *error);
Libro *libro_repo_buscar_id(LibroRepo *repo, int id);
Libro *libro_repo_buscar_isbn(LibroRepo *repo, const char *isbn);
bool libro_repo_eliminar_fisico(LibroRepo *repo, int id);
void libro_copiar(Libro *destino, const Libro *origen);

#endif
