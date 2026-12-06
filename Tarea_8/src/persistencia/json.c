#include "json.h"

#include <string.h>

#include "cJSON.h"
#include "util/fechas.h"
#include "util/memoria.h"
#include "util/texto.h"

static char *clonar_texto(const char *texto, Error *error) {
    size_t largo = strlen(texto) + 1;
    char *copia = (char *)mem_reservar(largo, error);
    if (copia != NULL) {
        memcpy(copia, texto, largo);
    }
    return copia;
}

static char *imprimir(cJSON *raiz, Error *error) {
    char *texto = cJSON_Print(raiz);
    cJSON_Delete(raiz);
    if (texto == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo serializar el JSON", NULL);
        return NULL;
    }
    char *copia = clonar_texto(texto, error);
    cJSON_free(texto);
    return copia;
}

static bool leer_entero(const cJSON *objeto, const char *nombre, int *valor) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, nombre);
    if (!cJSON_IsNumber(item)) {
        return false;
    }
    *valor = item->valueint;
    return true;
}

static bool leer_texto(const cJSON *objeto, const char *nombre, char *destino, size_t capacidad) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, nombre);
    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        return false;
    }
    texto_copiar(destino, capacidad, item->valuestring);
    return true;
}

static bool leer_booleano(const cJSON *objeto, const char *nombre, bool *valor) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, nombre);
    if (!cJSON_IsBool(item)) {
        return false;
    }
    *valor = cJSON_IsTrue(item) != 0;
    return true;
}

static bool leer_fecha(const cJSON *objeto, const char *nombre, Fecha *fecha, Error *error) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, nombre);
    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        error_definir(error, ERR_JSON, "Fecha ausente o invalida en JSON", nombre);
        return false;
    }
    return fecha_parsear(item->valuestring, fecha, error);
}

static cJSON *libro_a_json(const Libro *libro) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    cJSON_AddNumberToObject(o, "id", libro->id);
    cJSON_AddStringToObject(o, "isbn", libro->isbn);
    cJSON_AddStringToObject(o, "titulo", libro->titulo);
    cJSON_AddStringToObject(o, "autor", libro->autor);
    cJSON_AddStringToObject(o, "editorial", libro->editorial);
    cJSON_AddNumberToObject(o, "anio", libro->anio);
    cJSON_AddStringToObject(o, "categoria", libro->categoria);
    cJSON_AddNumberToObject(o, "cantidad_total", libro->cantidad_total);
    cJSON_AddNumberToObject(o, "cantidad_disponible", libro->cantidad_disponible);
    cJSON_AddBoolToObject(o, "eliminado", libro->eliminado);
    return o;
}

static cJSON *estudiante_a_json(const Estudiante *e) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    cJSON_AddNumberToObject(o, "id", e->id);
    cJSON_AddStringToObject(o, "matricula", e->matricula);
    cJSON_AddStringToObject(o, "nombre", e->nombre);
    cJSON_AddStringToObject(o, "carrera", e->carrera);
    cJSON_AddStringToObject(o, "correo", e->correo);
    cJSON_AddStringToObject(o, "telefono", e->telefono);
    cJSON_AddBoolToObject(o, "eliminado", e->eliminado);
    return o;
}

static cJSON *empleado_a_json(const Empleado *e) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    cJSON_AddNumberToObject(o, "id", e->id);
    cJSON_AddStringToObject(o, "nombre", e->nombre);
    cJSON_AddStringToObject(o, "cedula", e->cedula);
    cJSON_AddStringToObject(o, "cargo", e->cargo);
    cJSON_AddStringToObject(o, "correo", e->correo);
    cJSON_AddStringToObject(o, "telefono", e->telefono);
    cJSON_AddBoolToObject(o, "eliminado", e->eliminado);
    return o;
}

static cJSON *prestamo_a_json(const Prestamo *p) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    char f1[11], f2[11], f3[11];
    fecha_formatear(p->fecha_prestamo, f1, sizeof(f1));
    fecha_formatear(p->fecha_limite, f2, sizeof(f2));
    cJSON_AddNumberToObject(o, "id", p->id);
    cJSON_AddNumberToObject(o, "libro_id", p->libro_id);
    cJSON_AddNumberToObject(o, "estudiante_id", p->estudiante_id);
    cJSON_AddNumberToObject(o, "empleado_prestamo_id", p->empleado_prestamo_id);
    cJSON_AddStringToObject(o, "fecha_prestamo", f1);
    cJSON_AddStringToObject(o, "fecha_limite", f2);
    cJSON_AddStringToObject(o, "estado", p->estado == PRESTAMO_ACTIVO ? "ACTIVO" : "DEVUELTO");
    if (p->estado == PRESTAMO_DEVUELTO) {
        fecha_formatear(p->fecha_devolucion, f3, sizeof(f3));
        cJSON_AddStringToObject(o, "fecha_devolucion", f3);
        cJSON_AddNumberToObject(o, "empleado_devolucion_id", p->empleado_devolucion_id);
    } else {
        cJSON_AddNullToObject(o, "fecha_devolucion");
        cJSON_AddNullToObject(o, "empleado_devolucion_id");
    }
    cJSON_AddBoolToObject(o, "es_tardia", p->es_tardia);
    return o;
}

static cJSON *evento_a_json(const EventoHistorial *e) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    char ts[20];
    fecha_hora_formatear(e->timestamp, ts, sizeof(ts));
    cJSON_AddNumberToObject(o, "id", e->id);
    cJSON_AddStringToObject(o, "timestamp", ts);
    cJSON_AddStringToObject(o, "tipo", historial_tipo_texto(e->tipo));
    cJSON_AddStringToObject(o, "entidad", historial_entidad_texto(e->entidad));
    cJSON_AddNumberToObject(o, "entidad_id", e->entidad_id);
    cJSON_AddNumberToObject(o, "empleado_id", e->empleado_id);
    cJSON_AddStringToObject(o, "descripcion", e->descripcion);
    return o;
}

static cJSON *configuracion_a_json(const Configuracion *c) {
    cJSON *o = cJSON_CreateObject();
    if (o == NULL) return NULL;
    cJSON_AddNumberToObject(o, "version", 1);
    cJSON_AddNumberToObject(o, "dias_prestamo", c->dias_prestamo);
    cJSON_AddNumberToObject(o, "max_prestamos_estudiante", c->max_prestamos_estudiante);
    cJSON_AddStringToObject(o, "tema", c->tema);
    cJSON_AddStringToObject(o, "utf8", c->utf8);
    cJSON_AddBoolToObject(o, "respaldo_automatico", c->respaldo_automatico);
    return o;
}

static bool parsear_libro(const cJSON *o, Libro *libro, Error *error) {
    memset(libro, 0, sizeof(*libro));
    if (!leer_entero(o, "id", &libro->id) ||
        !leer_texto(o, "isbn", libro->isbn, sizeof(libro->isbn)) ||
        !leer_texto(o, "titulo", libro->titulo, sizeof(libro->titulo)) ||
        !leer_texto(o, "autor", libro->autor, sizeof(libro->autor)) ||
        !leer_texto(o, "editorial", libro->editorial, sizeof(libro->editorial)) ||
        !leer_entero(o, "anio", &libro->anio) ||
        !leer_texto(o, "categoria", libro->categoria, sizeof(libro->categoria)) ||
        !leer_entero(o, "cantidad_total", &libro->cantidad_total) ||
        !leer_entero(o, "cantidad_disponible", &libro->cantidad_disponible) ||
        !leer_booleano(o, "eliminado", &libro->eliminado)) {
        error_definir(error, ERR_JSON, "El libro tiene campos invalidos", "libros");
        return false;
    }
    return true;
}

static bool parsear_estudiante(const cJSON *o, Estudiante *e, Error *error) {
    memset(e, 0, sizeof(*e));
    if (!leer_entero(o, "id", &e->id) ||
        !leer_texto(o, "matricula", e->matricula, sizeof(e->matricula)) ||
        !leer_texto(o, "nombre", e->nombre, sizeof(e->nombre)) ||
        !leer_texto(o, "carrera", e->carrera, sizeof(e->carrera)) ||
        !leer_texto(o, "correo", e->correo, sizeof(e->correo)) ||
        !leer_texto(o, "telefono", e->telefono, sizeof(e->telefono)) ||
        !leer_booleano(o, "eliminado", &e->eliminado)) {
        error_definir(error, ERR_JSON, "El estudiante tiene campos invalidos", "estudiantes");
        return false;
    }
    return true;
}

static bool parsear_empleado(const cJSON *o, Empleado *e, Error *error) {
    memset(e, 0, sizeof(*e));
    if (!leer_entero(o, "id", &e->id) ||
        !leer_texto(o, "nombre", e->nombre, sizeof(e->nombre)) ||
        !leer_texto(o, "cedula", e->cedula, sizeof(e->cedula)) ||
        !leer_texto(o, "cargo", e->cargo, sizeof(e->cargo)) ||
        !leer_texto(o, "correo", e->correo, sizeof(e->correo)) ||
        !leer_texto(o, "telefono", e->telefono, sizeof(e->telefono)) ||
        !leer_booleano(o, "eliminado", &e->eliminado)) {
        error_definir(error, ERR_JSON, "El empleado tiene campos invalidos", "empleados");
        return false;
    }
    return true;
}

static bool parsear_prestamo(const cJSON *o, Prestamo *p, Error *error) {
    memset(p, 0, sizeof(*p));
    char estado[16];
    if (!leer_entero(o, "id", &p->id) ||
        !leer_entero(o, "libro_id", &p->libro_id) ||
        !leer_entero(o, "estudiante_id", &p->estudiante_id) ||
        !leer_entero(o, "empleado_prestamo_id", &p->empleado_prestamo_id) ||
        !leer_fecha(o, "fecha_prestamo", &p->fecha_prestamo, error) ||
        !leer_fecha(o, "fecha_limite", &p->fecha_limite, error) ||
        !leer_texto(o, "estado", estado, sizeof(estado)) ||
        !leer_booleano(o, "es_tardia", &p->es_tardia)) {
        error_definir(error, ERR_JSON, "El prestamo tiene campos invalidos", "prestamos");
        return false;
    }
    if (strcmp(estado, "ACTIVO") == 0) {
        p->estado = PRESTAMO_ACTIVO;
        p->empleado_devolucion_id = 0;
    } else if (strcmp(estado, "DEVUELTO") == 0) {
        p->estado = PRESTAMO_DEVUELTO;
        const cJSON *fd = cJSON_GetObjectItemCaseSensitive(o, "fecha_devolucion");
        const cJSON *ed = cJSON_GetObjectItemCaseSensitive(o, "empleado_devolucion_id");
        if (!cJSON_IsString(fd) || !fecha_parsear(fd->valuestring, &p->fecha_devolucion, error) ||
            !cJSON_IsNumber(ed)) {
            error_definir(error, ERR_JSON, "La devolucion del prestamo esta incompleta", "prestamos");
            return false;
        }
        p->empleado_devolucion_id = ed->valueint;
    } else {
        error_definir(error, ERR_JSON, "Estado de prestamo desconocido", "prestamos");
        return false;
    }
    return true;
}

static bool parsear_evento(const cJSON *o, EventoHistorial *e, Error *error) {
    memset(e, 0, sizeof(*e));
    char ts[20], tipo[24], entidad[24];
    if (!leer_entero(o, "id", &e->id) ||
        !leer_texto(o, "timestamp", ts, sizeof(ts)) ||
        !leer_texto(o, "tipo", tipo, sizeof(tipo)) ||
        !leer_texto(o, "entidad", entidad, sizeof(entidad)) ||
        !leer_entero(o, "entidad_id", &e->entidad_id) ||
        !leer_entero(o, "empleado_id", &e->empleado_id) ||
        !leer_texto(o, "descripcion", e->descripcion, sizeof(e->descripcion)) ||
        !fecha_hora_parsear(ts, &e->timestamp, error) ||
        !historial_tipo_parsear(tipo, &e->tipo) ||
        !historial_entidad_parsear(entidad, &e->entidad)) {
        error_definir(error, ERR_JSON, "El evento de historial tiene campos invalidos", "historial");
        return false;
    }
    return true;
}

static bool obtener_arreglo(const cJSON *raiz, const char *nombre, const cJSON **arreglo, Error *error) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(raiz, nombre);
    if (!cJSON_IsArray(item)) {
        error_definir(error, ERR_JSON, "Falta el arreglo de datos", nombre);
        return false;
    }
    *arreglo = item;
    return true;
}

static bool obtener_cabecera(const cJSON *raiz, int *siguiente_id, Error *error) {
    int version = 0;
    if (!leer_entero(raiz, "version", &version) || version != 1 ||
        !leer_entero(raiz, "siguiente_id", siguiente_id) || *siguiente_id < 1) {
        error_definir(error, ERR_JSON, "Cabecera JSON invalida", "version");
        return false;
    }
    return true;
}

char *json_libros_a_texto(const LibroRepo *repo, Error *error) {
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL || repo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el documento de libros", NULL);
        return NULL;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddNumberToObject(raiz, "siguiente_id", repo->siguiente_id);
    cJSON *arreglo = cJSON_AddArrayToObject(raiz, "libros");
    if (arreglo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el arreglo de libros", NULL);
        return NULL;
    }
    for (size_t i = 0; i < repo->libros.longitud; i++) {
        const Libro *libro = (const Libro *)vector_obtener_const(&repo->libros, i);
        cJSON *o = libro_a_json(libro);
        if (o == NULL || !cJSON_AddItemToArray(arreglo, o)) {
            cJSON_Delete(o);
            cJSON_Delete(raiz);
            error_definir(error, ERR_MEMORIA, "No se pudo serializar un libro", NULL);
            return NULL;
        }
    }
    return imprimir(raiz, error);
}

char *json_estudiantes_a_texto(const EstudianteRepo *repo, Error *error) {
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL || repo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el documento de estudiantes", NULL);
        return NULL;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddNumberToObject(raiz, "siguiente_id", repo->siguiente_id);
    cJSON *arreglo = cJSON_AddArrayToObject(raiz, "estudiantes");
    if (arreglo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el arreglo de estudiantes", NULL);
        return NULL;
    }
    for (size_t i = 0; i < repo->estudiantes.longitud; i++) {
        const Estudiante *e = (const Estudiante *)vector_obtener_const(&repo->estudiantes, i);
        cJSON *o = estudiante_a_json(e);
        if (o == NULL || !cJSON_AddItemToArray(arreglo, o)) {
            cJSON_Delete(o);
            cJSON_Delete(raiz);
            error_definir(error, ERR_MEMORIA, "No se pudo serializar un estudiante", NULL);
            return NULL;
        }
    }
    return imprimir(raiz, error);
}

char *json_empleados_a_texto(const EmpleadoRepo *repo, Error *error) {
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL || repo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el documento de empleados", NULL);
        return NULL;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddNumberToObject(raiz, "siguiente_id", repo->siguiente_id);
    cJSON *arreglo = cJSON_AddArrayToObject(raiz, "empleados");
    if (arreglo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el arreglo de empleados", NULL);
        return NULL;
    }
    for (size_t i = 0; i < repo->empleados.longitud; i++) {
        const Empleado *e = (const Empleado *)vector_obtener_const(&repo->empleados, i);
        cJSON *o = empleado_a_json(e);
        if (o == NULL || !cJSON_AddItemToArray(arreglo, o)) {
            cJSON_Delete(o);
            cJSON_Delete(raiz);
            error_definir(error, ERR_MEMORIA, "No se pudo serializar un empleado", NULL);
            return NULL;
        }
    }
    return imprimir(raiz, error);
}

char *json_prestamos_a_texto(const PrestamoRepo *repo, Error *error) {
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL || repo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el documento de prestamos", NULL);
        return NULL;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddNumberToObject(raiz, "siguiente_id", repo->siguiente_id);
    cJSON *arreglo = cJSON_AddArrayToObject(raiz, "prestamos");
    if (arreglo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el arreglo de prestamos", NULL);
        return NULL;
    }
    for (size_t i = 0; i < repo->prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&repo->prestamos, i);
        cJSON *o = prestamo_a_json(p);
        if (o == NULL || !cJSON_AddItemToArray(arreglo, o)) {
            cJSON_Delete(o);
            cJSON_Delete(raiz);
            error_definir(error, ERR_MEMORIA, "No se pudo serializar un prestamo", NULL);
            return NULL;
        }
    }
    return imprimir(raiz, error);
}

char *json_historial_a_texto(const HistorialRepo *repo, Error *error) {
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL || repo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el documento de historial", NULL);
        return NULL;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddNumberToObject(raiz, "siguiente_id", repo->siguiente_id);
    cJSON *arreglo = cJSON_AddArrayToObject(raiz, "eventos");
    if (arreglo == NULL) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el arreglo de eventos", NULL);
        return NULL;
    }
    for (size_t i = 0; i < repo->eventos.longitud; i++) {
        const EventoHistorial *e = (const EventoHistorial *)vector_obtener_const(&repo->eventos, i);
        cJSON *o = evento_a_json(e);
        if (o == NULL || !cJSON_AddItemToArray(arreglo, o)) {
            cJSON_Delete(o);
            cJSON_Delete(raiz);
            error_definir(error, ERR_MEMORIA, "No se pudo serializar un evento", NULL);
            return NULL;
        }
    }
    return imprimir(raiz, error);
}

char *json_configuracion_a_texto(const Configuracion *config, Error *error) {
    if (config == NULL) {
        error_definir(error, ERR_INTERNO, "Configuracion nula", NULL);
        return NULL;
    }
    return imprimir(configuracion_a_json(config), error);
}

bool json_texto_a_libros(const char *texto, LibroRepo *repo, Error *error) {
    if (texto == NULL || repo == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de libros invalido", "libros");
        return false;
    }
    const cJSON *arreglo = NULL;
    if (!obtener_cabecera(raiz, &repo->siguiente_id, error) ||
        !obtener_arreglo(raiz, "libros", &arreglo, error)) {
        cJSON_Delete(raiz);
        return false;
    }
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, arreglo) {
        Libro *libro = libro_repo_agregar(repo, error);
        if (libro == NULL || !parsear_libro(item, libro, error)) {
            cJSON_Delete(raiz);
            return false;
        }
    }
    cJSON_Delete(raiz);
    return true;
}

bool json_texto_a_estudiantes(const char *texto, EstudianteRepo *repo, Error *error) {
    if (texto == NULL || repo == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de estudiantes invalido", "estudiantes");
        return false;
    }
    const cJSON *arreglo = NULL;
    if (!obtener_cabecera(raiz, &repo->siguiente_id, error) ||
        !obtener_arreglo(raiz, "estudiantes", &arreglo, error)) {
        cJSON_Delete(raiz);
        return false;
    }
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, arreglo) {
        Estudiante *e = estudiante_repo_agregar(repo, error);
        if (e == NULL || !parsear_estudiante(item, e, error)) {
            cJSON_Delete(raiz);
            return false;
        }
    }
    cJSON_Delete(raiz);
    return true;
}

bool json_texto_a_empleados(const char *texto, EmpleadoRepo *repo, Error *error) {
    if (texto == NULL || repo == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de empleados invalido", "empleados");
        return false;
    }
    const cJSON *arreglo = NULL;
    if (!obtener_cabecera(raiz, &repo->siguiente_id, error) ||
        !obtener_arreglo(raiz, "empleados", &arreglo, error)) {
        cJSON_Delete(raiz);
        return false;
    }
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, arreglo) {
        Empleado *e = empleado_repo_agregar(repo, error);
        if (e == NULL || !parsear_empleado(item, e, error)) {
            cJSON_Delete(raiz);
            return false;
        }
    }
    cJSON_Delete(raiz);
    return true;
}

bool json_texto_a_prestamos(const char *texto, PrestamoRepo *repo, Error *error) {
    if (texto == NULL || repo == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de prestamos invalido", "prestamos");
        return false;
    }
    const cJSON *arreglo = NULL;
    if (!obtener_cabecera(raiz, &repo->siguiente_id, error) ||
        !obtener_arreglo(raiz, "prestamos", &arreglo, error)) {
        cJSON_Delete(raiz);
        return false;
    }
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, arreglo) {
        Prestamo *p = prestamo_repo_agregar(repo, error);
        if (p == NULL || !parsear_prestamo(item, p, error)) {
            cJSON_Delete(raiz);
            return false;
        }
    }
    cJSON_Delete(raiz);
    return true;
}

bool json_texto_a_historial(const char *texto, HistorialRepo *repo, Error *error) {
    if (texto == NULL || repo == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de historial invalido", "historial");
        return false;
    }
    const cJSON *arreglo = NULL;
    if (!obtener_cabecera(raiz, &repo->siguiente_id, error) ||
        !obtener_arreglo(raiz, "eventos", &arreglo, error)) {
        cJSON_Delete(raiz);
        return false;
    }
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, arreglo) {
        EventoHistorial *e = historial_repo_agregar(repo, error);
        if (e == NULL || !parsear_evento(item, e, error)) {
            cJSON_Delete(raiz);
            return false;
        }
    }
    cJSON_Delete(raiz);
    return true;
}

bool json_texto_a_configuracion(const char *texto, Configuracion *config, Error *error) {
    if (texto == NULL || config == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0') {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "JSON de configuracion invalido", "configuracion");
        return false;
    }
    int version = 0;
    Configuracion tmp;
    configuracion_por_defecto(&tmp);
    if (!leer_entero(raiz, "version", &version) || version != 1 ||
        !leer_entero(raiz, "dias_prestamo", &tmp.dias_prestamo) ||
        !leer_entero(raiz, "max_prestamos_estudiante", &tmp.max_prestamos_estudiante) ||
        !leer_texto(raiz, "tema", tmp.tema, sizeof(tmp.tema)) ||
        !leer_texto(raiz, "utf8", tmp.utf8, sizeof(tmp.utf8)) ||
        !leer_booleano(raiz, "respaldo_automatico", &tmp.respaldo_automatico)) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "Configuracion invalida", "configuracion");
        return false;
    }
    cJSON_Delete(raiz);
    if (!configuracion_validar(&tmp, error)) {
        return false;
    }
    *config = tmp;
    return true;
}

char *json_libro_a_texto(const Libro *libro, Error *error) {
    if (libro == NULL) {
        error_definir(error, ERR_INTERNO, "Libro nulo", NULL);
        return NULL;
    }
    return imprimir(libro_a_json(libro), error);
}

char *json_estudiante_a_texto(const Estudiante *estudiante, Error *error) {
    if (estudiante == NULL) {
        error_definir(error, ERR_INTERNO, "Estudiante nulo", NULL);
        return NULL;
    }
    return imprimir(estudiante_a_json(estudiante), error);
}

char *json_empleado_a_texto(const Empleado *empleado, Error *error) {
    if (empleado == NULL) {
        error_definir(error, ERR_INTERNO, "Empleado nulo", NULL);
        return NULL;
    }
    return imprimir(empleado_a_json(empleado), error);
}

char *json_prestamo_a_texto(const Prestamo *prestamo, Error *error) {
    if (prestamo == NULL) {
        error_definir(error, ERR_INTERNO, "Prestamo nulo", NULL);
        return NULL;
    }
    return imprimir(prestamo_a_json(prestamo), error);
}

char *json_evento_a_texto(const EventoHistorial *evento, Error *error) {
    if (evento == NULL) {
        error_definir(error, ERR_INTERNO, "Evento nulo", NULL);
        return NULL;
    }
    return imprimir(evento_a_json(evento), error);
}

static cJSON *parsear_documento_unico(const char *texto, const char *campo, Error *error) {
    if (texto == NULL) {
        error_definir(error, ERR_JSON, "Documento JSON nulo", campo);
        return NULL;
    }
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0' || !cJSON_IsObject(raiz)) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "Documento JSON invalido", campo);
        return NULL;
    }
    return raiz;
}

bool json_texto_a_libro(const char *texto, Libro *libro, Error *error) {
    cJSON *raiz = parsear_documento_unico(texto, "libro", error);
    if (raiz == NULL) {
        return false;
    }
    bool ok = parsear_libro(raiz, libro, error);
    cJSON_Delete(raiz);
    return ok;
}

bool json_texto_a_estudiante(const char *texto, Estudiante *estudiante, Error *error) {
    cJSON *raiz = parsear_documento_unico(texto, "estudiante", error);
    if (raiz == NULL) {
        return false;
    }
    bool ok = parsear_estudiante(raiz, estudiante, error);
    cJSON_Delete(raiz);
    return ok;
}

bool json_texto_a_empleado(const char *texto, Empleado *empleado, Error *error) {
    cJSON *raiz = parsear_documento_unico(texto, "empleado", error);
    if (raiz == NULL) {
        return false;
    }
    bool ok = parsear_empleado(raiz, empleado, error);
    cJSON_Delete(raiz);
    return ok;
}

bool json_texto_a_prestamo(const char *texto, Prestamo *prestamo, Error *error) {
    cJSON *raiz = parsear_documento_unico(texto, "prestamo", error);
    if (raiz == NULL) {
        return false;
    }
    bool ok = parsear_prestamo(raiz, prestamo, error);
    cJSON_Delete(raiz);
    return ok;
}

bool json_texto_a_evento(const char *texto, EventoHistorial *evento, Error *error) {
    cJSON *raiz = parsear_documento_unico(texto, "evento", error);
    if (raiz == NULL) {
        return false;
    }
    bool ok = parsear_evento(raiz, evento, error);
    cJSON_Delete(raiz);
    return ok;
}

bool json_texto_valido(const char *texto) {
    if (texto == NULL) return false;
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    bool ok = raiz != NULL && fin != NULL && *fin == '\0';
    cJSON_Delete(raiz);
    return ok;
}

bool json_equivalentes(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return false;
    }
    const char *fin_a = NULL;
    const char *fin_b = NULL;
    cJSON *ra = cJSON_ParseWithOpts(a, &fin_a, 1);
    cJSON *rb = cJSON_ParseWithOpts(b, &fin_b, 1);
    bool ok = ra != NULL && rb != NULL && fin_a != NULL && fin_b != NULL &&
              *fin_a == '\0' && *fin_b == '\0' && cJSON_Compare(ra, rb, 1) != 0;
    cJSON_Delete(ra);
    cJSON_Delete(rb);
    return ok;
}
