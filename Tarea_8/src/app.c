#include "app.h"

#include <stdio.h>
#include <string.h>

#include "dominio/devolucion.h"
#include "persistencia/archivo.h"
#include "persistencia/json.h"
#include "util/memoria.h"
#include "util/texto.h"
#include "util/validacion.h"

static bool preparar_evento(App *app, TipoEvento tipo, EntidadEvento entidad, int entidad_id,
                            int empleado_id, const char *descripcion,
                            EventoHistorial *evento, char **texto, Error *error) {
    evento->id = app->almacen.historial.siguiente_id;
    fecha_hora_ahora(&evento->timestamp);
    evento->tipo = tipo;
    evento->entidad = entidad;
    evento->entidad_id = entidad_id;
    evento->empleado_id = empleado_id;
    texto_copiar(evento->descripcion, sizeof(evento->descripcion), descripcion);
    *texto = json_evento_a_texto(evento, error);
    return *texto != NULL;
}

static bool confirmar_evento(App *app, const EventoHistorial *evento, Error *error) {
    EventoHistorial *destino = historial_repo_agregar(&app->almacen.historial, error);
    if (destino == NULL) {
        return false;
    }
    *destino = *evento;
    if (app->almacen.historial.siguiente_id < evento->id + 1) {
        app->almacen.historial.siguiente_id = evento->id + 1;
    }
    return true;
}

static void construir_derivado(char *buffer, size_t tam, int libro_id, int disponible) {
    snprintf(buffer, tam, "{\"libro_id\":%d,\"cantidad_disponible\":%d}", libro_id, disponible);
}

static bool validar_libro(const App *app, const Libro *libro, int id_excluido, Error *error) {
    if (!validar_isbn(libro->isbn, error)) return false;
    if (!validar_campo(libro->titulo, 200, "titulo", error)) return false;
    if (!validar_campo(libro->autor, 120, "autor", error)) return false;
    if (!validar_campo(libro->editorial, 120, "editorial", error)) return false;
    if (!validar_campo(libro->categoria, 60, "categoria", error)) return false;
    if (libro->anio < 1000 || libro->anio > 2100) {
        error_definir(error, ERR_VALIDACION, "El anio debe estar entre 1000 y 2100", "anio");
        return false;
    }
    if (libro->cantidad_total < 1 || libro->cantidad_total > 100000) {
        error_definir(error, ERR_VALIDACION, "La cantidad total debe estar entre 1 y 100000", "cantidad_total");
        return false;
    }
    const Libro *duplicado = libro_repo_buscar_isbn((LibroRepo *)&app->almacen.libros, libro->isbn);
    if (duplicado != NULL && duplicado->id != id_excluido) {
        error_definir(error, ERR_DUPLICADO, "El ISBN ya esta registrado", "isbn");
        return false;
    }
    return true;
}

static bool validar_estudiante(const App *app, const Estudiante *estudiante, int id_excluido, Error *error) {
    if (!validar_campo(estudiante->matricula, 30, "matricula", error)) return false;
    if (!validar_campo(estudiante->nombre, 120, "nombre", error)) return false;
    if (!validar_campo(estudiante->carrera, 80, "carrera", error)) return false;
    if (!validar_correo(estudiante->correo, error)) return false;
    if (!validar_telefono(estudiante->telefono, error)) return false;
    const Estudiante *duplicado = estudiante_repo_buscar_matricula((EstudianteRepo *)&app->almacen.estudiantes,
                                                                   estudiante->matricula);
    if (duplicado != NULL && duplicado->id != id_excluido) {
        error_definir(error, ERR_DUPLICADO, "La matricula ya esta registrada", "matricula");
        return false;
    }
    return true;
}

static bool validar_empleado(const App *app, const Empleado *empleado, int id_excluido, Error *error) {
    if (!validar_campo(empleado->nombre, 120, "nombre", error)) return false;
    if (!validar_campo(empleado->cedula, 30, "cedula", error)) return false;
    if (!validar_campo(empleado->cargo, 80, "cargo", error)) return false;
    if (!validar_correo(empleado->correo, error)) return false;
    if (!validar_telefono(empleado->telefono, error)) return false;
    const Empleado *duplicado = empleado_repo_buscar_cedula((EmpleadoRepo *)&app->almacen.empleados,
                                                            empleado->cedula);
    if (duplicado != NULL && duplicado->id != id_excluido) {
        error_definir(error, ERR_DUPLICADO, "La cedula ya esta registrada", "cedula");
        return false;
    }
    return true;
}

static void mensaje(App *app, const char *texto) {
    texto_copiar(app->ultimo_mensaje, sizeof(app->ultimo_mensaje), texto);
}

bool app_iniciar(App *app, const char *ruta_datos, Error *error) {
    if (app == NULL) {
        error_definir(error, ERR_INTERNO, "Aplicacion nula", NULL);
        return false;
    }
    memset(app, 0, sizeof(*app));
    char ruta[1024];
    if (ruta_datos != NULL && ruta_datos[0] != '\0') {
        texto_copiar(ruta, sizeof(ruta), ruta_datos);
    } else if (!ruta_por_defecto(ruta, sizeof(ruta), error)) {
        return false;
    }
    if (!almacen_inicializar(&app->almacen, ruta, error)) {
        return false;
    }
    for (size_t i = 0; i < app->almacen.empleados.empleados.longitud; i++) {
        const Empleado *e = (const Empleado *)vector_obtener_const(&app->almacen.empleados.empleados, i);
        if (e != NULL && !e->eliminado) {
            app->empleado_actual_id = e->id;
            break;
        }
    }
    mensaje(app, "Sistema iniciado");
    return true;
}

void app_cerrar(App *app) {
    if (app != NULL) {
        almacen_liberar(&app->almacen);
        memset(app, 0, sizeof(*app));
    }
}

const char *app_directorio(const App *app) { return app->almacen.directorio; }
bool app_solo_lectura(const App *app) { return app->almacen.solo_lectura; }
const char *app_advertencia(const App *app) { return app->almacen.advertencia; }
const char *app_ultimo_mensaje(const App *app) { return app->ultimo_mensaje; }

void app_establecer_empleado_actual(App *app, int empleado_id) {
    app->empleado_actual_id = empleado_id;
}

int app_empleado_actual(const App *app) { return app->empleado_actual_id; }

size_t app_libros_total(const App *app) { return app->almacen.libros.libros.longitud; }
size_t app_estudiantes_total(const App *app) { return app->almacen.estudiantes.estudiantes.longitud; }
size_t app_empleados_total(const App *app) { return app->almacen.empleados.empleados.longitud; }
size_t app_prestamos_total(const App *app) { return app->almacen.prestamos.prestamos.longitud; }
size_t app_historial_total(const App *app) { return app->almacen.historial.eventos.longitud; }

size_t app_libros_operativos(const App *app) {
    size_t total = 0;
    for (size_t i = 0; i < app_libros_total(app); i++) {
        if (!app_libro_indice(app, i)->eliminado) total++;
    }
    return total;
}

size_t app_estudiantes_operativos(const App *app) {
    size_t total = 0;
    for (size_t i = 0; i < app_estudiantes_total(app); i++) {
        if (!app_estudiante_indice(app, i)->eliminado) total++;
    }
    return total;
}

size_t app_empleados_operativos(const App *app) {
    size_t total = 0;
    for (size_t i = 0; i < app_empleados_total(app); i++) {
        if (!app_empleado_indice(app, i)->eliminado) total++;
    }
    return total;
}

size_t app_prestamos_activos(const App *app) {
    size_t total = 0;
    for (size_t i = 0; i < app_prestamos_total(app); i++) {
        if (app_prestamo_indice(app, i)->estado == PRESTAMO_ACTIVO) total++;
    }
    return total;
}

const Libro *app_libro_indice(const App *app, size_t indice) {
    return (const Libro *)vector_obtener_const(&app->almacen.libros.libros, indice);
}

const Estudiante *app_estudiante_indice(const App *app, size_t indice) {
    return (const Estudiante *)vector_obtener_const(&app->almacen.estudiantes.estudiantes, indice);
}

const Empleado *app_empleado_indice(const App *app, size_t indice) {
    return (const Empleado *)vector_obtener_const(&app->almacen.empleados.empleados, indice);
}

const Prestamo *app_prestamo_indice(const App *app, size_t indice) {
    return (const Prestamo *)vector_obtener_const(&app->almacen.prestamos.prestamos, indice);
}

const EventoHistorial *app_historial_indice(const App *app, size_t indice) {
    return (const EventoHistorial *)vector_obtener_const(&app->almacen.historial.eventos, indice);
}

const Configuracion *app_configuracion(const App *app) { return &app->almacen.config; }

const Libro *app_libro_por_id(const App *app, int id) {
    return libro_repo_buscar_id((LibroRepo *)&app->almacen.libros, id);
}

const Estudiante *app_estudiante_por_id(const App *app, int id) {
    return estudiante_repo_buscar_id((EstudianteRepo *)&app->almacen.estudiantes, id);
}

const Empleado *app_empleado_por_id(const App *app, int id) {
    return empleado_repo_buscar_id((EmpleadoRepo *)&app->almacen.empleados, id);
}

const Prestamo *app_prestamo_por_id(const App *app, int id) {
    return prestamo_repo_buscar_id((PrestamoRepo *)&app->almacen.prestamos, id);
}

int app_prestamos_activos_por_libro(const App *app, int libro_id) {
    return prestamo_contar_activos_por_libro(&app->almacen.prestamos, libro_id);
}

int app_prestamos_activos_por_estudiante(const App *app, int estudiante_id) {
    return prestamo_contar_activos_por_estudiante(&app->almacen.prestamos, estudiante_id);
}

bool app_prestamo_vencido(const Prestamo *prestamo, Fecha hoy) {
    return prestamo != NULL && prestamo->estado == PRESTAMO_ACTIVO &&
           fecha_comparar(prestamo->fecha_limite, hoy) < 0;
}

int app_dias_retraso(const Prestamo *prestamo, Fecha hoy) {
    if (prestamo == NULL) return 0;
    int dias = fecha_diferencia_dias(hoy, prestamo->fecha_limite);
    return dias > 0 ? dias : 0;
}

bool app_libro_agregar(App *app, const Libro *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Libro libro = *datos;
    libro.id = app->almacen.libros.siguiente_id;
    libro.cantidad_disponible = libro.cantidad_total;
    libro.eliminado = false;
    if (!validar_libro(app, &libro, 0, error)) return false;

    char *payload = json_libro_a_texto(&libro, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Alta de libro: %s", libro.titulo);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_ALTA, ENTIDAD_LIBRO, libro.id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "LIBRO_ALTA", payload, evento_texto,
                                           libro.id, evento.id,
                                           app->almacen.libros.siguiente_id + 1,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    Libro *destino = libro_repo_agregar(&app->almacen.libros, error);
    if (destino == NULL) return false;
    *destino = libro;
    app->almacen.libros.siguiente_id = libro.id + 1;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_libros(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Libro registrado");
    return true;
}

bool app_libro_modificar(App *app, int id, const Libro *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Libro *existente = libro_repo_buscar_id(&app->almacen.libros, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El libro no existe o esta dado de baja", "id");
        return false;
    }
    Libro libro = *datos;
    libro.id = id;
    libro.eliminado = false;
    if (!validar_libro(app, &libro, id, error)) return false;
    int activos = app_prestamos_activos_por_libro(app, id);
    if (libro.cantidad_total < activos) {
        char mensaje_error[128];
        snprintf(mensaje_error, sizeof(mensaje_error),
                 "La cantidad total no puede ser menor que %d prestamos activos", activos);
        error_definir(error, ERR_VALIDACION, mensaje_error, "cantidad_total");
        return false;
    }
    libro.cantidad_disponible = libro.cantidad_total - activos;

    char *payload = json_libro_a_texto(&libro, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Modificacion de libro: %s", libro.titulo);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_MODIFICACION, ENTIDAD_LIBRO, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "LIBRO_MODIFICACION", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    *existente = libro;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_libros(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Libro modificado");
    return true;
}

bool app_libro_baja(App *app, int id, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Libro *existente = libro_repo_buscar_id(&app->almacen.libros, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El libro no existe o ya esta dado de baja", "id");
        return false;
    }
    if (app_prestamos_activos_por_libro(app, id) > 0) {
        error_definir(error, ERR_CONFLICTO, "El libro tiene prestamos activos; primero deben devolverse", "libro");
        return false;
    }
    Libro libro = *existente;
    libro.eliminado = true;

    char *payload = json_libro_a_texto(&libro, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Baja de libro: %s", libro.titulo);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_BAJA, ENTIDAD_LIBRO, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "LIBRO_BAJA", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    existente->eliminado = true;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_libros(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Libro dado de baja");
    return true;
}

bool app_estudiante_agregar(App *app, const Estudiante *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Estudiante estudiante = *datos;
    estudiante.id = app->almacen.estudiantes.siguiente_id;
    estudiante.eliminado = false;
    if (!validar_estudiante(app, &estudiante, 0, error)) return false;

    char *payload = json_estudiante_a_texto(&estudiante, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Alta de estudiante: %s", estudiante.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_ALTA, ENTIDAD_ESTUDIANTE, estudiante.id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "ESTUDIANTE_ALTA", payload, evento_texto,
                                           estudiante.id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id + 1,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    Estudiante *destino = estudiante_repo_agregar(&app->almacen.estudiantes, error);
    if (destino == NULL) return false;
    *destino = estudiante;
    app->almacen.estudiantes.siguiente_id = estudiante.id + 1;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_estudiantes(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Estudiante registrado");
    return true;
}

bool app_estudiante_modificar(App *app, int id, const Estudiante *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Estudiante *existente = estudiante_repo_buscar_id(&app->almacen.estudiantes, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El estudiante no existe o esta dado de baja", "id");
        return false;
    }
    Estudiante estudiante = *datos;
    estudiante.id = id;
    estudiante.eliminado = false;
    if (!validar_estudiante(app, &estudiante, id, error)) return false;

    char *payload = json_estudiante_a_texto(&estudiante, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Modificacion de estudiante: %s", estudiante.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_MODIFICACION, ENTIDAD_ESTUDIANTE, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "ESTUDIANTE_MODIFICACION", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    *existente = estudiante;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_estudiantes(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Estudiante modificado");
    return true;
}

bool app_estudiante_baja(App *app, int id, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Estudiante *existente = estudiante_repo_buscar_id(&app->almacen.estudiantes, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El estudiante no existe o ya esta dado de baja", "id");
        return false;
    }
    if (app_prestamos_activos_por_estudiante(app, id) > 0) {
        error_definir(error, ERR_CONFLICTO, "El estudiante tiene prestamos activos; primero deben devolverse", "estudiante");
        return false;
    }
    Estudiante estudiante = *existente;
    estudiante.eliminado = true;

    char *payload = json_estudiante_a_texto(&estudiante, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Baja de estudiante: %s", estudiante.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_BAJA, ENTIDAD_ESTUDIANTE, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "ESTUDIANTE_BAJA", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    existente->eliminado = true;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_estudiantes(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Estudiante dado de baja");
    return true;
}

bool app_empleado_agregar(App *app, const Empleado *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Empleado empleado = *datos;
    empleado.id = app->almacen.empleados.siguiente_id;
    empleado.eliminado = false;
    if (!validar_empleado(app, &empleado, 0, error)) return false;

    char *payload = json_empleado_a_texto(&empleado, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Alta de empleado: %s", empleado.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_ALTA, ENTIDAD_EMPLEADO, empleado.id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "EMPLEADO_ALTA", payload, evento_texto,
                                           empleado.id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id + 1,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    Empleado *destino = empleado_repo_agregar(&app->almacen.empleados, error);
    if (destino == NULL) return false;
    *destino = empleado;
    app->almacen.empleados.siguiente_id = empleado.id + 1;
    if (app->empleado_actual_id == 0) {
        app->empleado_actual_id = empleado.id;
    }
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_empleados(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Empleado registrado");
    return true;
}

bool app_empleado_modificar(App *app, int id, const Empleado *datos, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Empleado *existente = empleado_repo_buscar_id(&app->almacen.empleados, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El empleado no existe o esta dado de baja", "id");
        return false;
    }
    Empleado empleado = *datos;
    empleado.id = id;
    empleado.eliminado = false;
    if (!validar_empleado(app, &empleado, id, error)) return false;

    char *payload = json_empleado_a_texto(&empleado, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Modificacion de empleado: %s", empleado.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_MODIFICACION, ENTIDAD_EMPLEADO, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "EMPLEADO_MODIFICACION", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    *existente = empleado;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_empleados(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Empleado modificado");
    return true;
}

bool app_empleado_baja(App *app, int id, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Empleado *existente = empleado_repo_buscar_id(&app->almacen.empleados, id);
    if (existente == NULL || existente->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El empleado no existe o ya esta dado de baja", "id");
        return false;
    }
    for (size_t i = 0; i < app_prestamos_total(app); i++) {
        const Prestamo *p = app_prestamo_indice(app, i);
        if (p->estado == PRESTAMO_ACTIVO && p->empleado_prestamo_id == id) {
            error_definir(error, ERR_CONFLICTO, "El empleado es responsable de prestamos activos", "empleado");
            return false;
        }
    }
    Empleado empleado = *existente;
    empleado.eliminado = true;

    char *payload = json_empleado_a_texto(&empleado, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[320];
    snprintf(descripcion, sizeof(descripcion), "Baja de empleado: %s", empleado.nombre);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_BAJA, ENTIDAD_EMPLEADO, id,
                         app->empleado_actual_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    bool abierto = almacen_abrir_operacion(&app->almacen, "EMPLEADO_BAJA", payload, evento_texto,
                                           id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           NULL, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    existente->eliminado = true;
    if (app->empleado_actual_id == id) {
        app->empleado_actual_id = 0;
    }
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_empleados(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Empleado dado de baja");
    return true;
}

bool app_prestamo_crear(App *app, int libro_id, int estudiante_id, int empleado_id,
                        Fecha fecha_prestamo, Fecha fecha_limite, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Libro *libro = libro_repo_buscar_id(&app->almacen.libros, libro_id);
    Estudiante *estudiante = estudiante_repo_buscar_id(&app->almacen.estudiantes, estudiante_id);
    Empleado *empleado = empleado_repo_buscar_id(&app->almacen.empleados, empleado_id);
    if (libro == NULL || libro->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El libro no existe o esta dado de baja", "libro");
        return false;
    }
    if (estudiante == NULL || estudiante->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El estudiante no existe o esta dado de baja", "estudiante");
        return false;
    }
    if (empleado == NULL || empleado->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El responsable no esta disponible", "empleado");
        return false;
    }
    if (libro->cantidad_disponible <= 0) {
        error_definir(error, ERR_CONFLICTO, "No hay ejemplares disponibles del libro", "libro");
        return false;
    }
    Fecha hoy = fecha_hoy();
    if (!fecha_es_valida(fecha_prestamo) || !fecha_es_valida(fecha_limite)) {
        error_definir(error, ERR_VALIDACION, "Las fechas del prestamo no son validas", "fecha");
        return false;
    }
    if (fecha_comparar(fecha_prestamo, hoy) > 0) {
        error_definir(error, ERR_VALIDACION, "La fecha de prestamo no puede ser futura", "fecha_prestamo");
        return false;
    }
    if (fecha_comparar(fecha_limite, fecha_prestamo) < 0) {
        error_definir(error, ERR_VALIDACION, "La fecha limite no puede ser anterior al prestamo", "fecha_limite");
        return false;
    }
    if (prestamo_existe_activo(&app->almacen.prestamos, libro_id, estudiante_id)) {
        error_definir(error, ERR_DUPLICADO, "El estudiante ya tiene un prestamo activo de este libro", "prestamo");
        return false;
    }
    int activos = app_prestamos_activos_por_estudiante(app, estudiante_id);
    if (activos >= app->almacen.config.max_prestamos_estudiante) {
        error_definir(error, ERR_CONFLICTO, "El estudiante alcanzo el limite de prestamos activos", "prestamo");
        return false;
    }

    Prestamo prestamo;
    memset(&prestamo, 0, sizeof(prestamo));
    prestamo.id = app->almacen.prestamos.siguiente_id;
    prestamo.libro_id = libro_id;
    prestamo.estudiante_id = estudiante_id;
    prestamo.empleado_prestamo_id = empleado_id;
    prestamo.fecha_prestamo = fecha_prestamo;
    prestamo.fecha_limite = fecha_limite;
    prestamo.estado = PRESTAMO_ACTIVO;
    prestamo.es_tardia = false;

    char *payload = json_prestamo_a_texto(&prestamo, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[220];
    snprintf(descripcion, sizeof(descripcion), "Prestamo del libro %d al estudiante %d", libro_id, estudiante_id);
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_PRESTAMO, ENTIDAD_PRESTAMO, prestamo.id,
                         empleado_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    char derivado[128];
    construir_derivado(derivado, sizeof(derivado), libro_id, libro->cantidad_disponible - 1);
    bool abierto = almacen_abrir_operacion(&app->almacen, "PRESTAMO", payload, evento_texto,
                                           prestamo.id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id + 1,
                                           app->almacen.historial.siguiente_id + 1,
                                           derivado, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    Prestamo *destino = prestamo_repo_agregar(&app->almacen.prestamos, error);
    if (destino == NULL) return false;
    *destino = prestamo;
    app->almacen.prestamos.siguiente_id = prestamo.id + 1;
    libro->cantidad_disponible--;
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_prestamos(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error) ||
        !almacen_guardar_libros(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, "Prestamo registrado");
    return true;
}

bool app_prestamo_devolver(App *app, int prestamo_id, int empleado_id,
                           Fecha fecha_devolucion, Error *error) {
    if (app_solo_lectura(app)) {
        error_definir(error, ERR_CONFLICTO, "La aplicacion esta en modo de solo lectura", NULL);
        return false;
    }
    Prestamo *prestamo = prestamo_repo_buscar_id(&app->almacen.prestamos, prestamo_id);
    if (prestamo == NULL) {
        error_definir(error, ERR_NO_ENCONTRADO, "El prestamo no fue encontrado", "prestamo");
        return false;
    }
    if (prestamo->estado != PRESTAMO_ACTIVO) {
        error_definir(error, ERR_CONFLICTO, "El prestamo ya fue devuelto", "prestamo");
        return false;
    }
    Empleado *empleado = empleado_repo_buscar_id(&app->almacen.empleados, empleado_id);
    if (empleado == NULL || empleado->eliminado) {
        error_definir(error, ERR_NO_ENCONTRADO, "El responsable no esta disponible", "empleado");
        return false;
    }
    Libro *libro = libro_repo_buscar_id(&app->almacen.libros, prestamo->libro_id);
    if (libro == NULL) {
        error_definir(error, ERR_CONFLICTO, "El libro del prestamo no existe", "libro");
        return false;
    }
    if (libro->cantidad_disponible >= libro->cantidad_total) {
        error_definir(error, ERR_CONFLICTO, "La disponibilidad ya esta en el maximo; datos inconsistentes", "libro");
        return false;
    }
    if (!fecha_es_valida(fecha_devolucion)) {
        error_definir(error, ERR_VALIDACION, "La fecha de devolucion no es valida", "fecha");
        return false;
    }
    if (fecha_comparar(fecha_devolucion, prestamo->fecha_prestamo) < 0) {
        error_definir(error, ERR_VALIDACION, "La devolucion no puede ser anterior al prestamo", "fecha");
        return false;
    }
    if (fecha_comparar(fecha_devolucion, fecha_hoy()) > 0) {
        error_definir(error, ERR_VALIDACION, "La fecha de devolucion no puede ser futura", "fecha");
        return false;
    }

    Prestamo actualizado = *prestamo;
    actualizado.estado = PRESTAMO_DEVUELTO;
    actualizado.fecha_devolucion = fecha_devolucion;
    actualizado.empleado_devolucion_id = empleado_id;
    actualizado.es_tardia = devolucion_es_tardia(prestamo, fecha_devolucion);

    char *payload = json_prestamo_a_texto(&actualizado, error);
    EventoHistorial evento;
    char *evento_texto = NULL;
    char descripcion[220];
    snprintf(descripcion, sizeof(descripcion), "Devolucion del prestamo %d%s",
             prestamo_id, actualizado.es_tardia ? " (tardia)" : "");
    if (payload == NULL ||
        !preparar_evento(app, EVENTO_DEVOLUCION, ENTIDAD_PRESTAMO, prestamo_id,
                         empleado_id, descripcion, &evento, &evento_texto, error)) {
        mem_liberar(payload);
        return false;
    }
    char derivado[128];
    construir_derivado(derivado, sizeof(derivado), libro->id, libro->cantidad_disponible + 1);
    bool abierto = almacen_abrir_operacion(&app->almacen, "DEVOLUCION", payload, evento_texto,
                                           prestamo_id, evento.id,
                                           app->almacen.libros.siguiente_id,
                                           app->almacen.estudiantes.siguiente_id,
                                           app->almacen.empleados.siguiente_id,
                                           app->almacen.prestamos.siguiente_id,
                                           app->almacen.historial.siguiente_id + 1,
                                           derivado, error);
    mem_liberar(payload);
    mem_liberar(evento_texto);
    if (!abierto) return false;

    *prestamo = actualizado;
    if (libro->cantidad_disponible < libro->cantidad_total) {
        libro->cantidad_disponible++;
    }
    if (!confirmar_evento(app, &evento, error)) return false;
    if (!almacen_guardar_prestamos(&app->almacen, error) ||
        !almacen_guardar_historial(&app->almacen, error) ||
        !almacen_guardar_libros(&app->almacen, error)) return false;
    if (!almacen_cerrar_operacion(&app->almacen, error)) return false;
    mensaje(app, actualizado.es_tardia ? "Devolucion registrada con tardanza" : "Devolucion registrada");
    return true;
}

bool app_configuracion_actualizar(App *app, const Configuracion *config, Error *error) {
    if (!configuracion_validar(config, error)) {
        return false;
    }
    Configuracion anterior = app->almacen.config;
    app->almacen.config = *config;
    if (!almacen_guardar_configuracion(&app->almacen, error)) {
        app->almacen.config = anterior;
        return false;
    }
    mensaje(app, "Configuracion guardada");
    return true;
}

bool app_respaldo_crear(App *app, char *ruta_salida, size_t tam, Error *error) {
    return almacen_crear_respaldo(&app->almacen, ruta_salida, tam, error);
}

bool app_journal_limpio(const App *app) {
    return almacen_journal_limpio(&app->almacen);
}
