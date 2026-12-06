#ifndef BIBLIOTECA_PERSISTENCIA_JSON_H
#define BIBLIOTECA_PERSISTENCIA_JSON_H

#include <stdbool.h>

#include "dominio/empleado.h"
#include "dominio/estudiante.h"
#include "dominio/historial.h"
#include "dominio/libro.h"
#include "dominio/prestamo.h"
#include "persistencia/configuracion.h"
#include "util/error.h"

char *json_libros_a_texto(const LibroRepo *repo, Error *error);
char *json_estudiantes_a_texto(const EstudianteRepo *repo, Error *error);
char *json_empleados_a_texto(const EmpleadoRepo *repo, Error *error);
char *json_prestamos_a_texto(const PrestamoRepo *repo, Error *error);
char *json_historial_a_texto(const HistorialRepo *repo, Error *error);
char *json_configuracion_a_texto(const Configuracion *config, Error *error);
char *json_libro_a_texto(const Libro *libro, Error *error);
char *json_estudiante_a_texto(const Estudiante *estudiante, Error *error);
char *json_empleado_a_texto(const Empleado *empleado, Error *error);
char *json_prestamo_a_texto(const Prestamo *prestamo, Error *error);
char *json_evento_a_texto(const EventoHistorial *evento, Error *error);

bool json_texto_a_libros(const char *texto, LibroRepo *repo, Error *error);
bool json_texto_a_estudiantes(const char *texto, EstudianteRepo *repo, Error *error);
bool json_texto_a_empleados(const char *texto, EmpleadoRepo *repo, Error *error);
bool json_texto_a_prestamos(const char *texto, PrestamoRepo *repo, Error *error);
bool json_texto_a_historial(const char *texto, HistorialRepo *repo, Error *error);
bool json_texto_a_configuracion(const char *texto, Configuracion *config, Error *error);
bool json_texto_a_libro(const char *texto, Libro *libro, Error *error);
bool json_texto_a_estudiante(const char *texto, Estudiante *estudiante, Error *error);
bool json_texto_a_empleado(const char *texto, Empleado *empleado, Error *error);
bool json_texto_a_prestamo(const char *texto, Prestamo *prestamo, Error *error);
bool json_texto_a_evento(const char *texto, EventoHistorial *evento, Error *error);

bool json_texto_valido(const char *texto);
bool json_equivalentes(const char *a, const char *b);

#endif
