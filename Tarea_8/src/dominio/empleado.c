#include "empleado.h"

#include "util/texto.h"

bool empleado_repo_inicializar(EmpleadoRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de empleados nulo", NULL);
        return false;
    }
    repo->siguiente_id = 1;
    return vector_inicializar(&repo->empleados, sizeof(Empleado), error);
}

void empleado_repo_liberar(EmpleadoRepo *repo) {
    if (repo != NULL) {
        vector_liberar(&repo->empleados);
    }
}

Empleado *empleado_repo_agregar(EmpleadoRepo *repo, Error *error) {
    if (repo == NULL) {
        error_definir(error, ERR_INTERNO, "Repositorio de empleados nulo", NULL);
        return NULL;
    }
    return (Empleado *)vector_agregar(&repo->empleados, error);
}

Empleado *empleado_repo_buscar_id(EmpleadoRepo *repo, int id) {
    if (repo == NULL || id <= 0) {
        return NULL;
    }
    for (size_t i = 0; i < repo->empleados.longitud; i++) {
        Empleado *e = (Empleado *)vector_obtener(&repo->empleados, i);
        if (e != NULL && e->id == id) {
            return e;
        }
    }
    return NULL;
}

Empleado *empleado_repo_buscar_cedula(EmpleadoRepo *repo, const char *cedula) {
    if (repo == NULL || cedula == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < repo->empleados.longitud; i++) {
        Empleado *e = (Empleado *)vector_obtener(&repo->empleados, i);
        if (e != NULL && texto_comparar_ci(e->cedula, cedula)) {
            return e;
        }
    }
    return NULL;
}

void empleado_copiar(Empleado *destino, const Empleado *origen) {
    if (destino != NULL && origen != NULL) {
        *destino = *origen;
    }
}
