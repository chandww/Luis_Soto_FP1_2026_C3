#ifndef BIBLIOTECA_DOMINIO_EMPLEADO_H
#define BIBLIOTECA_DOMINIO_EMPLEADO_H

#include <stdbool.h>

#include "util/error.h"
#include "util/memoria.h"

typedef struct Empleado {
    int id;
    char nombre[121];
    char cedula[31];
    char cargo[81];
    char correo[121];
    char telefono[31];
    bool eliminado;
} Empleado;

typedef struct EmpleadoRepo {
    Vector empleados;
    int siguiente_id;
} EmpleadoRepo;

bool empleado_repo_inicializar(EmpleadoRepo *repo, Error *error);
void empleado_repo_liberar(EmpleadoRepo *repo);
Empleado *empleado_repo_agregar(EmpleadoRepo *repo, Error *error);
Empleado *empleado_repo_buscar_id(EmpleadoRepo *repo, int id);
Empleado *empleado_repo_buscar_cedula(EmpleadoRepo *repo, const char *cedula);
void empleado_copiar(Empleado *destino, const Empleado *origen);

#endif
