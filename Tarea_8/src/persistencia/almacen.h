#ifndef BIBLIOTECA_PERSISTENCIA_ALMACEN_H
#define BIBLIOTECA_PERSISTENCIA_ALMACEN_H

#include <stdbool.h>
#include <stddef.h>

#include "dominio/empleado.h"
#include "dominio/estudiante.h"
#include "dominio/historial.h"
#include "dominio/libro.h"
#include "dominio/prestamo.h"
#include "persistencia/configuracion.h"
#include "persistencia/journal.h"
#include "util/error.h"

typedef struct Almacen {
    char directorio[1024];
    LibroRepo libros;
    EstudianteRepo estudiantes;
    EmpleadoRepo empleados;
    PrestamoRepo prestamos;
    HistorialRepo historial;
    Configuracion config;
    Journal journal;
    bool solo_lectura;
    bool operacion_abierta;
    char advertencia[320];
} Almacen;

bool almacen_inicializar(Almacen *almacen, const char *directorio, Error *error);
void almacen_liberar(Almacen *almacen);
bool almacen_recalcular_disponibilidad(Almacen *almacen);
bool almacen_validar_referencias(Almacen *almacen, Error *error);

bool almacen_guardar_libros(Almacen *almacen, Error *error);
bool almacen_guardar_estudiantes(Almacen *almacen, Error *error);
bool almacen_guardar_empleados(Almacen *almacen, Error *error);
bool almacen_guardar_prestamos(Almacen *almacen, Error *error);
bool almacen_guardar_historial(Almacen *almacen, Error *error);
bool almacen_guardar_configuracion(Almacen *almacen, Error *error);

bool almacen_abrir_operacion(Almacen *almacen, const char *tipo,
                             const char *payload, const char *evento,
                             int id_entidad, int id_evento,
                             int objetivo_libros, int objetivo_estudiantes,
                             int objetivo_empleados, int objetivo_prestamos,
                             int objetivo_historial, const char *derivado,
                             Error *error);
bool almacen_cerrar_operacion(Almacen *almacen, Error *error);
bool almacen_reproducir_journal(Almacen *almacen, Error *error);
bool almacen_journal_limpio(const Almacen *almacen);
bool almacen_crear_respaldo(Almacen *almacen, char *ruta_salida, size_t tam, Error *error);

#endif
