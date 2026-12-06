#ifndef BIBLIOTECA_APP_H
#define BIBLIOTECA_APP_H

#include <stdbool.h>
#include <stddef.h>

#include "persistencia/almacen.h"
#include "util/error.h"
#include "util/fechas.h"

typedef struct App {
    Almacen almacen;
    int empleado_actual_id;
    char ultimo_mensaje[256];
} App;

bool app_iniciar(App *app, const char *ruta_datos, Error *error);
void app_cerrar(App *app);
const char *app_directorio(const App *app);
bool app_solo_lectura(const App *app);
const char *app_advertencia(const App *app);
const char *app_ultimo_mensaje(const App *app);
void app_establecer_empleado_actual(App *app, int empleado_id);
int app_empleado_actual(const App *app);

size_t app_libros_total(const App *app);
size_t app_libros_operativos(const App *app);
size_t app_estudiantes_total(const App *app);
size_t app_estudiantes_operativos(const App *app);
size_t app_empleados_total(const App *app);
size_t app_empleados_operativos(const App *app);
size_t app_prestamos_total(const App *app);
size_t app_prestamos_activos(const App *app);
size_t app_historial_total(const App *app);

const Libro *app_libro_indice(const App *app, size_t indice);
const Estudiante *app_estudiante_indice(const App *app, size_t indice);
const Empleado *app_empleado_indice(const App *app, size_t indice);
const Prestamo *app_prestamo_indice(const App *app, size_t indice);
const EventoHistorial *app_historial_indice(const App *app, size_t indice);
const Configuracion *app_configuracion(const App *app);

const Libro *app_libro_por_id(const App *app, int id);
const Estudiante *app_estudiante_por_id(const App *app, int id);
const Empleado *app_empleado_por_id(const App *app, int id);
const Prestamo *app_prestamo_por_id(const App *app, int id);

int app_prestamos_activos_por_libro(const App *app, int libro_id);
int app_prestamos_activos_por_estudiante(const App *app, int estudiante_id);
bool app_prestamo_vencido(const Prestamo *prestamo, Fecha hoy);
int app_dias_retraso(const Prestamo *prestamo, Fecha hoy);

bool app_libro_agregar(App *app, const Libro *datos, Error *error);
bool app_libro_modificar(App *app, int id, const Libro *datos, Error *error);
bool app_libro_baja(App *app, int id, Error *error);

bool app_estudiante_agregar(App *app, const Estudiante *datos, Error *error);
bool app_estudiante_modificar(App *app, int id, const Estudiante *datos, Error *error);
bool app_estudiante_baja(App *app, int id, Error *error);

bool app_empleado_agregar(App *app, const Empleado *datos, Error *error);
bool app_empleado_modificar(App *app, int id, const Empleado *datos, Error *error);
bool app_empleado_baja(App *app, int id, Error *error);

bool app_prestamo_crear(App *app, int libro_id, int estudiante_id, int empleado_id,
                        Fecha fecha_prestamo, Fecha fecha_limite, Error *error);
bool app_prestamo_devolver(App *app, int prestamo_id, int empleado_id,
                           Fecha fecha_devolucion, Error *error);

bool app_configuracion_actualizar(App *app, const Configuracion *config, Error *error);
bool app_respaldo_crear(App *app, char *ruta_salida, size_t tam, Error *error);
bool app_journal_limpio(const App *app);

#endif
