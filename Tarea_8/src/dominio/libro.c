#include "libro.h"

#include <string.h>

#include "util/texto.h"

bool libro_repo_inicializar(LibroRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de libros nulo", NULL);
        return false;
    }
    repo->siguiente_id = 1;
    return vector_inicializar(&repo->libros, sizeof(Libro), error);
}

void libro_repo_liberar(LibroRepo *repo) {
    if (repo != NULL) {
        vector_liberar(&repo->libros);
    }
}

Libro *libro_repo_agregar(LibroRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de libros nulo", NULL);
        return NULL;
    }
    return (Libro *)vector_agregar(&repo->libros, error);
}

Libro *libro_repo_buscar_id(LibroRepo *repo, int id) {
    if (repo == NULL || id <= 0) {
        return NULL;
    }
    for (size_t i = 0; i < repo->libros.longitud; i++) {
        Libro *libro = (Libro *)vector_obtener(&repo->libros, i);
        if (libro != NULL && libro->id == id) {
            return libro;
        }
    }
    return NULL;
}

Libro *libro_repo_buscar_isbn(LibroRepo *repo, const char *isbn) {
    if (repo == NULL || isbn == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < repo->libros.longitud; i++) {
        Libro *libro = (Libro *)vector_obtener(&repo->libros, i);
        if (libro != NULL && texto_comparar_ci(libro->isbn, isbn)) {
            return libro;
        }
    }
    return NULL;
}

bool libro_repo_eliminar_fisico(LibroRepo *repo, int id) {
    if (repo == NULL) {
        return false;
    }
    for (size_t i = 0; i < repo->libros.longitud; i++) {
        Libro *libro = (Libro *)vector_obtener(&repo->libros, i);
        if (libro != NULL && libro->id == id) {
            return vector_eliminar(&repo->libros, i);
        }
    }
    return false;
}

void libro_copiar(Libro *destino, const Libro *origen) {
    if (destino != NULL && origen != NULL) {
        *destino = *origen;
    }
}
