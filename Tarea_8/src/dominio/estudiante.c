#include "estudiante.h"

#include "util/texto.h"

bool estudiante_repo_inicializar(EstudianteRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de estudiantes nulo", NULL);
        return false;
    }
    repo->siguiente_id = 1;
    return vector_inicializar(&repo->estudiantes, sizeof(Estudiante), error);
}

void estudiante_repo_liberar(EstudianteRepo *repo) {
    if (repo != NULL) {
        vector_liberar(&repo->estudiantes);
    }
}

Estudiante *estudiante_repo_agregar(EstudianteRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de estudiantes nulo", NULL);
        return NULL;
    }
    return (Estudiante *)vector_agregar(&repo->estudiantes, error);
}

Estudiante *estudiante_repo_buscar_id(EstudianteRepo *repo, int id) {
    if (repo == NULL || id <= 0) {
        return NULL;
    }
    for (size_t i = 0; i < repo->estudiantes.longitud; i++) {
        Estudiante *e = (Estudiante *)vector_obtener(&repo->estudiantes, i);
        if (e != NULL && e->id == id) {
            return e;
        }
    }
    return NULL;
}

Estudiante *estudiante_repo_buscar_matricula(EstudianteRepo *repo, const char *matricula) {
    if (repo == NULL || matricula == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < repo->estudiantes.longitud; i++) {
        Estudiante *e = (Estudiante *)vector_obtener(&repo->estudiantes, i);
        if (e != NULL && texto_comparar_ci(e->matricula, matricula)) {
            return e;
        }
    }
    return NULL;
}

void estudiante_copiar(Estudiante *destino, const Estudiante *origen) {
    if (destino != NULL && origen != NULL) {
        *destino = *origen;
    }
}
