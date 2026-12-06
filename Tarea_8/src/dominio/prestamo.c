#include "prestamo.h"

bool prestamo_repo_inicializar(PrestamoRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de prestamos nulo", NULL);
        return false;
    }
    repo->siguiente_id = 1;
    return vector_inicializar(&repo->prestamos, sizeof(Prestamo), error);
}

void prestamo_repo_liberar(PrestamoRepo *repo) {
    if (repo != NULL) {
        vector_liberar(&repo->prestamos);
    }
}

Prestamo *prestamo_repo_agregar(PrestamoRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de prestamos nulo", NULL);
        return NULL;
    }
    return (Prestamo *)vector_agregar(&repo->prestamos, error);
}

Prestamo *prestamo_repo_buscar_id(PrestamoRepo *repo, int id) {
    if (repo == NULL || id <= 0) {
        return NULL;
    }
    for (size_t i = 0; i < repo->prestamos.longitud; i++) {
        Prestamo *p = (Prestamo *)vector_obtener(&repo->prestamos, i);
        if (p != NULL && p->id == id) {
            return p;
        }
    }
    return NULL;
}

int prestamo_contar_activos_por_libro(const PrestamoRepo *repo, int libro_id) {
    if (repo == NULL) {
        return 0;
    }
    int total = 0;
    for (size_t i = 0; i < repo->prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&repo->prestamos, i);
        if (p != NULL && p->estado == PRESTAMO_ACTIVO && p->libro_id == libro_id) {
            total++;
        }
    }
    return total;
}

int prestamo_contar_activos_por_estudiante(const PrestamoRepo *repo, int estudiante_id) {
    if (repo == NULL) {
        return 0;
    }
    int total = 0;
    for (size_t i = 0; i < repo->prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&repo->prestamos, i);
        if (p != NULL && p->estado == PRESTAMO_ACTIVO && p->estudiante_id == estudiante_id) {
            total++;
        }
    }
    return total;
}

bool prestamo_existe_activo(const PrestamoRepo *repo, int libro_id, int estudiante_id) {
    if (repo == NULL) {
        return false;
    }
    for (size_t i = 0; i < repo->prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&repo->prestamos, i);
        if (p != NULL && p->estado == PRESTAMO_ACTIVO &&
            p->libro_id == libro_id && p->estudiante_id == estudiante_id) {
            return true;
        }
    }
    return false;
}

void prestamo_copiar(Prestamo *destino, const Prestamo *origen) {
    if (destino != NULL && origen != NULL) {
        *destino = *origen;
    }
}
