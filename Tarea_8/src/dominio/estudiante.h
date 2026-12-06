#ifndef BIBLIOTECA_DOMINIO_ESTUDIANTE_H
#define BIBLIOTECA_DOMINIO_ESTUDIANTE_H

#include <stdbool.h>

#include "util/error.h"
#include "util/memoria.h"

typedef struct Estudiante {
    int id;
    char matricula[31];
    char nombre[121];
    char carrera[81];
    char correo[121];
    char telefono[31];
    bool eliminado;
} Estudiante;

typedef struct EstudianteRepo {
    Vector estudiantes;
    int siguiente_id;
} EstudianteRepo;

bool estudiante_repo_inicializar(EstudianteRepo *repo, Error *error);
void estudiante_repo_liberar(EstudianteRepo *repo);
Estudiante *estudiante_repo_agregar(EstudianteRepo *repo, Error *error);
Estudiante *estudiante_repo_buscar_id(EstudianteRepo *repo, int id);
Estudiante *estudiante_repo_buscar_matricula(EstudianteRepo *repo, const char *matricula);
void estudiante_copiar(Estudiante *destino, const Estudiante *origen);

#endif
