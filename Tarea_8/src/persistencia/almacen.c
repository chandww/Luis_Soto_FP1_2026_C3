#include "almacen.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "persistencia/archivo.h"
#include "persistencia/json.h"
#include "util/fechas.h"
#include "util/memoria.h"
#include "util/texto.h"

typedef bool (*ParseFn)(const char *, void *, Error *);
typedef void (*LimpiarFn)(void *);
typedef bool (*GuardarFn)(Almacen *, Error *);

static const char *NOMBRE_LIBROS = "libros.json";
static const char *NOMBRE_ESTUDIANTES = "estudiantes.json";
static const char *NOMBRE_EMPLEADOS = "empleados.json";
static const char *NOMBRE_PRESTAMOS = "prestamos.json";
static const char *NOMBRE_HISTORIAL = "historial.json";
static const char *NOMBRE_CONFIGURACION = "configuracion.json";

static void limpiar_libros(void *p) {
    LibroRepo *r = (LibroRepo *)p;
    vector_limpiar(&r->libros);
    r->siguiente_id = 1;
}

static void limpiar_estudiantes(void *p) {
    EstudianteRepo *r = (EstudianteRepo *)p;
    vector_limpiar(&r->estudiantes);
    r->siguiente_id = 1;
}

static void limpiar_empleados(void *p) {
    EmpleadoRepo *r = (EmpleadoRepo *)p;
    vector_limpiar(&r->empleados);
    r->siguiente_id = 1;
}

static void limpiar_prestamos(void *p) {
    PrestamoRepo *r = (PrestamoRepo *)p;
    vector_limpiar(&r->prestamos);
    r->siguiente_id = 1;
}

static void limpiar_historial(void *p) {
    HistorialRepo *r = (HistorialRepo *)p;
    vector_limpiar(&r->eventos);
    r->siguiente_id = 1;
}

static bool parsear_libros_texto(const char *texto, void *destino, Error *error) {
    return json_texto_a_libros(texto, (LibroRepo *)destino, error);
}

static bool parsear_estudiantes_texto(const char *texto, void *destino, Error *error) {
    return json_texto_a_estudiantes(texto, (EstudianteRepo *)destino, error);
}

static bool parsear_empleados_texto(const char *texto, void *destino, Error *error) {
    return json_texto_a_empleados(texto, (EmpleadoRepo *)destino, error);
}

static bool parsear_prestamos_texto(const char *texto, void *destino, Error *error) {
    return json_texto_a_prestamos(texto, (PrestamoRepo *)destino, error);
}

static bool parsear_historial_texto(const char *texto, void *destino, Error *error) {
    return json_texto_a_historial(texto, (HistorialRepo *)destino, error);
}

static bool guardar_texto(const char *ruta, const char *texto, Error *error) {
    if (!json_texto_valido(texto)) {
        error_definir(error, ERR_JSON, "Se intento guardar un documento JSON invalido", "json");
        return false;
    }
    return archivo_escribir_atomico(ruta, texto, error);
}

bool almacen_guardar_libros(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_LIBROS);
    char *texto = json_libros_a_texto(&almacen->libros, error);
    if (texto == NULL) return false;
    bool ok = guardar_texto(ruta, texto, error);
    mem_liberar(texto);
    if (!ok) almacen->solo_lectura = true;
    return ok;
}

bool almacen_guardar_estudiantes(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_ESTUDIANTES);
    char *texto = json_estudiantes_a_texto(&almacen->estudiantes, error);
    if (texto == NULL) return false;
    bool ok = guardar_texto(ruta, texto, error);
    mem_liberar(texto);
    if (!ok) almacen->solo_lectura = true;
    return ok;
}

bool almacen_guardar_empleados(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_EMPLEADOS);
    char *texto = json_empleados_a_texto(&almacen->empleados, error);
    if (texto == NULL) return false;
    bool ok = guardar_texto(ruta, texto, error);
    mem_liberar(texto);
    if (!ok) almacen->solo_lectura = true;
    return ok;
}

bool almacen_guardar_prestamos(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_PRESTAMOS);
    char *texto = json_prestamos_a_texto(&almacen->prestamos, error);
    if (texto == NULL) return false;
    bool ok = guardar_texto(ruta, texto, error);
    mem_liberar(texto);
    if (!ok) almacen->solo_lectura = true;
    return ok;
}

bool almacen_guardar_historial(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_HISTORIAL);
    char *texto = json_historial_a_texto(&almacen->historial, error);
    if (texto == NULL) return false;
    bool ok = guardar_texto(ruta, texto, error);
    mem_liberar(texto);
    if (!ok) almacen->solo_lectura = true;
    return ok;
}

bool almacen_guardar_configuracion(Almacen *almacen, Error *error) {
    char ruta[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_CONFIGURACION);
    return configuracion_guardar(ruta, &almacen->config, error);
}

static void reparar_siguiente_id(int *siguiente, int maximo) {
    if (*siguiente < maximo + 1) {
        *siguiente = maximo + 1;
    }
}

static void reparar_ids(Almacen *almacen) {
    int maximo = 0;
    for (size_t i = 0; i < almacen->libros.libros.longitud; i++) {
        const Libro *l = (const Libro *)vector_obtener_const(&almacen->libros.libros, i);
        if (l->id > maximo) maximo = l->id;
    }
    reparar_siguiente_id(&almacen->libros.siguiente_id, maximo);
    maximo = 0;
    for (size_t i = 0; i < almacen->estudiantes.estudiantes.longitud; i++) {
        const Estudiante *e = (const Estudiante *)vector_obtener_const(&almacen->estudiantes.estudiantes, i);
        if (e->id > maximo) maximo = e->id;
    }
    reparar_siguiente_id(&almacen->estudiantes.siguiente_id, maximo);
    maximo = 0;
    for (size_t i = 0; i < almacen->empleados.empleados.longitud; i++) {
        const Empleado *e = (const Empleado *)vector_obtener_const(&almacen->empleados.empleados, i);
        if (e->id > maximo) maximo = e->id;
    }
    reparar_siguiente_id(&almacen->empleados.siguiente_id, maximo);
    maximo = 0;
    for (size_t i = 0; i < almacen->prestamos.prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&almacen->prestamos.prestamos, i);
        if (p->id > maximo) maximo = p->id;
    }
    reparar_siguiente_id(&almacen->prestamos.siguiente_id, maximo);
    maximo = 0;
    for (size_t i = 0; i < almacen->historial.eventos.longitud; i++) {
        const EventoHistorial *e = (const EventoHistorial *)vector_obtener_const(&almacen->historial.eventos, i);
        if (e->id > maximo) maximo = e->id;
    }
    reparar_siguiente_id(&almacen->historial.siguiente_id, maximo);
}

static bool cargar_coleccion(Almacen *almacen, const char *nombre, size_t limite,
                             ParseFn parsear, LimpiarFn limpiar, void *destino,
                             GuardarFn guardar, Error *error) {
    char ruta[1024];
    char ruta_bak[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, nombre);
    ruta_unir(ruta_bak, sizeof(ruta_bak), almacen->directorio, nombre);
    strcat(ruta_bak, ".bak");

    if (!archivo_existe(ruta)) {
        limpiar(destino);
        return guardar(almacen, error);
    }

    char *texto = NULL;
    Error local;
    error_limpiar(&local);
    if (archivo_leer_texto(ruta, limite, &texto, &local) && parsear(texto, destino, &local)) {
        mem_liberar(texto);
        return true;
    }
    mem_liberar(texto);
    texto = NULL;

    char cuarentena[1200];
    char marca[32];
    marca_tiempo_archivo(marca, sizeof(marca));
    snprintf(cuarentena, sizeof(cuarentena), "%s.corrupto-%s", ruta, marca);
    Error mover;
    error_limpiar(&mover);
    (void)archivo_renombrar(ruta, cuarentena, &mover);

    limpiar(destino);
    error_limpiar(&local);
    if (archivo_existe(ruta_bak) &&
        archivo_leer_texto(ruta_bak, limite, &texto, &local) &&
        parsear(texto, destino, &local)) {
        Error restaurar;
        error_limpiar(&restaurar);
        bool ok = archivo_escribir_atomico(ruta, texto, &restaurar);
        mem_liberar(texto);
        if (!ok) {
            error_definir(error, ERR_IO, "No se pudo restaurar el respaldo del archivo de datos", nombre);
            return false;
        }
        return true;
    }
    mem_liberar(texto);
    limpiar(destino);
    error_definir(error, ERR_JSON, "El archivo de datos y su respaldo son invalidos", nombre);
    return false;
}

static bool cargar_configuracion(Almacen *almacen, Error *error) {
    char ruta[1024];
    char ruta_bak[1024];
    ruta_unir(ruta, sizeof(ruta), almacen->directorio, NOMBRE_CONFIGURACION);
    ruta_unir(ruta_bak, sizeof(ruta_bak), almacen->directorio, NOMBRE_CONFIGURACION);
    strcat(ruta_bak, ".bak");

    configuracion_por_defecto(&almacen->config);
    if (!archivo_existe(ruta)) {
        return almacen_guardar_configuracion(almacen, error);
    }
    char *texto = NULL;
    Error local;
    error_limpiar(&local);
    configuracion_por_defecto(&almacen->config);
    if (archivo_leer_texto(ruta, 64u * 1024u, &texto, &local) &&
        json_texto_a_configuracion(texto, &almacen->config, &local)) {
        mem_liberar(texto);
        return true;
    }
    mem_liberar(texto);
    texto = NULL;

    char cuarentena[1200];
    char marca[32];
    marca_tiempo_archivo(marca, sizeof(marca));
    snprintf(cuarentena, sizeof(cuarentena), "%s.corrupto-%s", ruta, marca);
    Error mover;
    error_limpiar(&mover);
    (void)archivo_renombrar(ruta, cuarentena, &mover);

    configuracion_por_defecto(&almacen->config);
    error_limpiar(&local);
    if (archivo_existe(ruta_bak) &&
        archivo_leer_texto(ruta_bak, 64u * 1024u, &texto, &local) &&
        json_texto_a_configuracion(texto, &almacen->config, &local)) {
        Error restaurar;
        error_limpiar(&restaurar);
        bool ok = archivo_escribir_atomico(ruta, texto, &restaurar);
        mem_liberar(texto);
        return ok;
    }
    mem_liberar(texto);
    configuracion_por_defecto(&almacen->config);
    error_definir(error, ERR_JSON, "La configuracion y su respaldo son invalidos", NOMBRE_CONFIGURACION);
    return false;
}

bool almacen_recalcular_disponibilidad(Almacen *almacen) {
    for (size_t i = 0; i < almacen->libros.libros.longitud; i++) {
        Libro *libro = (Libro *)vector_obtener(&almacen->libros.libros, i);
        int activos = prestamo_contar_activos_por_libro(&almacen->prestamos, libro->id);
        int disponible = libro->cantidad_total - activos;
        if (disponible < 0) {
            disponible = 0;
            snprintf(almacen->advertencia, sizeof(almacen->advertencia),
                     "El libro %d tiene mas prestamos activos que ejemplares totales", libro->id);
            almacen->solo_lectura = true;
        }
        if (disponible > libro->cantidad_total) {
            disponible = libro->cantidad_total;
        }
        libro->cantidad_disponible = disponible;
    }
    return true;
}

bool almacen_validar_referencias(Almacen *almacen, Error *error) {
    for (size_t i = 0; i < almacen->prestamos.prestamos.longitud; i++) {
        const Prestamo *p = (const Prestamo *)vector_obtener_const(&almacen->prestamos.prestamos, i);
        const Libro *libro = libro_repo_buscar_id(&almacen->libros, p->libro_id);
        const Estudiante *estudiante = estudiante_repo_buscar_id(&almacen->estudiantes, p->estudiante_id);
        const Empleado *empleado = empleado_repo_buscar_id(&almacen->empleados, p->empleado_prestamo_id);
        if (libro == NULL || estudiante == NULL || empleado == NULL) {
            almacen->solo_lectura = true;
            snprintf(almacen->advertencia, sizeof(almacen->advertencia),
                     "El prestamo %d tiene referencias inexistentes", p->id);
            error_definir(error, ERR_CONFLICTO, "Hay prestamos con referencias inexistentes", "prestamos");
            return false;
        }
        if (p->estado == PRESTAMO_ACTIVO && libro->eliminado) {
            almacen->solo_lectura = true;
            snprintf(almacen->advertencia, sizeof(almacen->advertencia),
                     "El libro %d esta dado de baja con prestamos activos", libro->id);
        }
    }
    return true;
}

bool almacen_inicializar(Almacen *almacen, const char *directorio, Error *error) {
    if (almacen == NULL || directorio == NULL || directorio[0] == '\0') {
        error_definir(error, ERR_INTERNO, "Almacen o directorio nulo", NULL);
        return false;
    }
    memset(almacen, 0, sizeof(*almacen));
    texto_copiar(almacen->directorio, sizeof(almacen->directorio), directorio);

    if (!libro_repo_inicializar(&almacen->libros, error) ||
        !estudiante_repo_inicializar(&almacen->estudiantes, error) ||
        !empleado_repo_inicializar(&almacen->empleados, error) ||
        !prestamo_repo_inicializar(&almacen->prestamos, error) ||
        !historial_repo_inicializar(&almacen->historial, error)) {
        almacen_liberar(almacen);
        return false;
    }
    if (!directorio_crear(almacen->directorio, error)) {
        almacen_liberar(almacen);
        return false;
    }
    if (!cargar_coleccion(almacen, NOMBRE_LIBROS, 64u * 1024u * 1024u,
                          parsear_libros_texto, limpiar_libros, &almacen->libros,
                          almacen_guardar_libros, error) ||
        !cargar_coleccion(almacen, NOMBRE_ESTUDIANTES, 64u * 1024u * 1024u,
                          parsear_estudiantes_texto, limpiar_estudiantes, &almacen->estudiantes,
                          almacen_guardar_estudiantes, error) ||
        !cargar_coleccion(almacen, NOMBRE_EMPLEADOS, 64u * 1024u * 1024u,
                          parsear_empleados_texto, limpiar_empleados, &almacen->empleados,
                          almacen_guardar_empleados, error) ||
        !cargar_coleccion(almacen, NOMBRE_PRESTAMOS, 64u * 1024u * 1024u,
                          parsear_prestamos_texto, limpiar_prestamos, &almacen->prestamos,
                          almacen_guardar_prestamos, error) ||
        !cargar_coleccion(almacen, NOMBRE_HISTORIAL, 64u * 1024u * 1024u,
                          parsear_historial_texto, limpiar_historial, &almacen->historial,
                          almacen_guardar_historial, error) ||
        !cargar_configuracion(almacen, error)) {
        almacen_liberar(almacen);
        return false;
    }

    if (!journal_inicializar(&almacen->journal, almacen->directorio, error)) {
        almacen_liberar(almacen);
        return false;
    }
    if (journal_esta_pendiente(&almacen->journal)) {
        Error replay;
        error_limpiar(&replay);
        if (almacen_reproducir_journal(almacen, &replay)) {
            snprintf(almacen->advertencia, sizeof(almacen->advertencia),
                     "Se completo la operacion pendiente del journal");
        } else {
            almacen->solo_lectura = true;
            snprintf(almacen->advertencia, sizeof(almacen->advertencia),
                     "Journal pendiente no reproducible: %s", replay.mensaje);
        }
    }

    reparar_ids(almacen);
    almacen_recalcular_disponibilidad(almacen);
    Error referencias;
    error_limpiar(&referencias);
    (void)almacen_validar_referencias(almacen, &referencias);

    if (!almacen->solo_lectura) {
        (void)almacen_guardar_libros(almacen, error);
        (void)almacen_guardar_estudiantes(almacen, error);
        (void)almacen_guardar_empleados(almacen, error);
        (void)almacen_guardar_prestamos(almacen, error);
        (void)almacen_guardar_historial(almacen, error);
    }
    return true;
}

void almacen_liberar(Almacen *almacen) {
    if (almacen == NULL) {
        return;
    }
    journal_liberar(&almacen->journal);
    libro_repo_liberar(&almacen->libros);
    estudiante_repo_liberar(&almacen->estudiantes);
    empleado_repo_liberar(&almacen->empleados);
    prestamo_repo_liberar(&almacen->prestamos);
    historial_repo_liberar(&almacen->historial);
}

static cJSON *objeto_desde_texto(const char *texto) {
    if (texto == NULL) {
        return NULL;
    }
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0' || !cJSON_IsObject(raiz)) {
        cJSON_Delete(raiz);
        return NULL;
    }
    return raiz;
}

bool almacen_abrir_operacion(Almacen *almacen, const char *tipo,
                             const char *payload, const char *evento,
                             int id_entidad, int id_evento,
                             int objetivo_libros, int objetivo_estudiantes,
                             int objetivo_empleados, int objetivo_prestamos,
                             int objetivo_historial, const char *derivado,
                             Error *error) {
    if (almacen->solo_lectura || almacen->operacion_abierta) {
        error_definir(error, ERR_CONFLICTO, "No se aceptan operaciones nuevas en este estado", "journal");
        return false;
    }
    cJSON *payload_json = objeto_desde_texto(payload);
    cJSON *evento_json = objeto_desde_texto(evento);
    cJSON *derivado_json = NULL;
    if (derivado != NULL) {
        derivado_json = objeto_desde_texto(derivado);
    }
    if (payload_json == NULL || evento_json == NULL || (derivado != NULL && derivado_json == NULL)) {
        cJSON_Delete(payload_json);
        cJSON_Delete(evento_json);
        cJSON_Delete(derivado_json);
        error_definir(error, ERR_JSON, "El payload o el evento de la operacion son invalidos", "journal");
        return false;
    }

    char timestamp[20];
    FechaHora ahora;
    fecha_hora_ahora(&ahora);
    fecha_hora_formatear(ahora, timestamp, sizeof(timestamp));

    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL) {
        cJSON_Delete(payload_json);
        cJSON_Delete(evento_json);
        cJSON_Delete(derivado_json);
        error_definir(error, ERR_MEMORIA, "No se pudo crear el journal pendiente", NULL);
        return false;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddStringToObject(raiz, "estado", "PENDIENTE");
    cJSON_AddStringToObject(raiz, "tipo", tipo);
    cJSON_AddStringToObject(raiz, "timestamp", timestamp);
    cJSON *ids = cJSON_AddObjectToObject(raiz, "ids_reservados");
    cJSON_AddNumberToObject(ids, "entidad", id_entidad);
    cJSON_AddNumberToObject(ids, "evento", id_evento);
    cJSON *objetivos = cJSON_AddObjectToObject(raiz, "siguiente_id_objetivo");
    cJSON_AddNumberToObject(objetivos, "libros", objetivo_libros);
    cJSON_AddNumberToObject(objetivos, "estudiantes", objetivo_estudiantes);
    cJSON_AddNumberToObject(objetivos, "empleados", objetivo_empleados);
    cJSON_AddNumberToObject(objetivos, "prestamos", objetivo_prestamos);
    cJSON_AddNumberToObject(objetivos, "historial", objetivo_historial);
    cJSON_AddItemToObject(raiz, "payload", payload_json);
    cJSON_AddItemToObject(raiz, "evento", evento_json);
    if (derivado_json != NULL) {
        cJSON_AddItemToObject(raiz, "derivado", derivado_json);
    } else {
        cJSON_AddNullToObject(raiz, "derivado");
    }
    char *texto = cJSON_Print(raiz);
    cJSON_Delete(raiz);
    if (texto == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo serializar el journal pendiente", NULL);
        return false;
    }
    bool ok = journal_escribir_pendiente(&almacen->journal, texto, error);
    cJSON_free(texto);
    if (ok) {
        almacen->operacion_abierta = true;
    }
    return ok;
}

bool almacen_cerrar_operacion(Almacen *almacen, Error *error) {
    FechaHora ahora;
    fecha_hora_ahora(&ahora);
    if (!journal_escribir_limpio(&almacen->journal, ahora, error)) {
        almacen->solo_lectura = true;
        return false;
    }
    almacen->operacion_abierta = false;
    return true;
}

bool almacen_journal_limpio(const Almacen *almacen) {
    return almacen != NULL && !almacen->operacion_abierta && !journal_esta_pendiente(&almacen->journal);
}

static bool aplicar_entidad(Almacen *almacen, const char *tipo, const char *payload, Error *error) {
    if (strncmp(tipo, "LIBRO_", 6) == 0) {
        Libro libro;
        if (!json_texto_a_libro(payload, &libro, error)) return false;
        Libro *existente = libro_repo_buscar_id(&almacen->libros, libro.id);
        if (existente != NULL) {
            if (strcmp(tipo, "LIBRO_ALTA") == 0) {
                char *actual = json_libro_a_texto(existente, error);
                bool igual = actual != NULL && json_equivalentes(actual, payload);
                mem_liberar(actual);
                if (!igual) {
                    error_definir(error, ERR_CONFLICTO, "El ID reservado del libro esta ocupado por otro registro", "libros");
                    return false;
                }
                return true;
            }
            *existente = libro;
            return true;
        }
        Libro *nuevo = libro_repo_agregar(&almacen->libros, error);
        if (nuevo == NULL) return false;
        *nuevo = libro;
        return true;
    }
    if (strncmp(tipo, "ESTUDIANTE_", 11) == 0) {
        Estudiante estudiante;
        if (!json_texto_a_estudiante(payload, &estudiante, error)) return false;
        Estudiante *existente = estudiante_repo_buscar_id(&almacen->estudiantes, estudiante.id);
        if (existente != NULL) {
            if (strcmp(tipo, "ESTUDIANTE_ALTA") == 0) {
                char *actual = json_estudiante_a_texto(existente, error);
                bool igual = actual != NULL && json_equivalentes(actual, payload);
                mem_liberar(actual);
                if (!igual) {
                    error_definir(error, ERR_CONFLICTO, "El ID reservado del estudiante esta ocupado", "estudiantes");
                    return false;
                }
                return true;
            }
            *existente = estudiante;
            return true;
        }
        Estudiante *nuevo = estudiante_repo_agregar(&almacen->estudiantes, error);
        if (nuevo == NULL) return false;
        *nuevo = estudiante;
        return true;
    }
    if (strncmp(tipo, "EMPLEADO_", 9) == 0) {
        Empleado empleado;
        if (!json_texto_a_empleado(payload, &empleado, error)) return false;
        Empleado *existente = empleado_repo_buscar_id(&almacen->empleados, empleado.id);
        if (existente != NULL) {
            if (strcmp(tipo, "EMPLEADO_ALTA") == 0) {
                char *actual = json_empleado_a_texto(existente, error);
                bool igual = actual != NULL && json_equivalentes(actual, payload);
                mem_liberar(actual);
                if (!igual) {
                    error_definir(error, ERR_CONFLICTO, "El ID reservado del empleado esta ocupado", "empleados");
                    return false;
                }
                return true;
            }
            *existente = empleado;
            return true;
        }
        Empleado *nuevo = empleado_repo_agregar(&almacen->empleados, error);
        if (nuevo == NULL) return false;
        *nuevo = empleado;
        return true;
    }
    if (strcmp(tipo, "PRESTAMO") == 0 || strcmp(tipo, "DEVOLUCION") == 0) {
        Prestamo prestamo;
        if (!json_texto_a_prestamo(payload, &prestamo, error)) return false;
        Prestamo *existente = prestamo_repo_buscar_id(&almacen->prestamos, prestamo.id);
        if (existente != NULL) {
            *existente = prestamo;
            return true;
        }
        Prestamo *nuevo = prestamo_repo_agregar(&almacen->prestamos, error);
        if (nuevo == NULL) return false;
        *nuevo = prestamo;
        return true;
    }
    error_definir(error, ERR_JSON, "Tipo de operacion de journal desconocido", "journal");
    return false;
}

static bool aplicar_evento(Almacen *almacen, const char *evento, Error *error) {
    EventoHistorial nuevo;
    if (!json_texto_a_evento(evento, &nuevo, error)) return false;
    EventoHistorial *existente = historial_repo_buscar_id(&almacen->historial, nuevo.id);
    if (existente != NULL) {
        char *actual = json_evento_a_texto(existente, error);
        bool igual = actual != NULL && json_equivalentes(actual, evento);
        mem_liberar(actual);
        if (!igual) {
            error_definir(error, ERR_CONFLICTO, "El evento reservado esta ocupado por otro registro", "historial");
            return false;
        }
        return true;
    }
    EventoHistorial *destino = historial_repo_agregar(&almacen->historial, error);
    if (destino == NULL) return false;
    *destino = nuevo;
    return true;
}

static int leer_objetivo(const cJSON *objetivos, const char *nombre) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objetivos, nombre);
    return cJSON_IsNumber(item) ? item->valueint : 0;
}

static void aplicar_objetivo(int *siguiente, int objetivo) {
    if (objetivo > *siguiente) {
        *siguiente = objetivo;
    }
}

bool almacen_reproducir_journal(Almacen *almacen, Error *error) {
    const char *documento = journal_documento_pendiente(&almacen->journal);
    if (documento == NULL) {
        return true;
    }
    cJSON *raiz = objeto_desde_texto(documento);
    if (raiz == NULL) {
        almacen->solo_lectura = true;
        error_definir(error, ERR_JSON, "El journal pendiente no se puede interpretar", "journal");
        return false;
    }
    const cJSON *tipo_item = cJSON_GetObjectItemCaseSensitive(raiz, "tipo");
    const cJSON *payload_item = cJSON_GetObjectItemCaseSensitive(raiz, "payload");
    const cJSON *evento_item = cJSON_GetObjectItemCaseSensitive(raiz, "evento");
    const cJSON *objetivos = cJSON_GetObjectItemCaseSensitive(raiz, "siguiente_id_objetivo");
    if (!cJSON_IsString(tipo_item) || !cJSON_IsObject(payload_item) ||
        !cJSON_IsObject(evento_item) || !cJSON_IsObject(objetivos)) {
        cJSON_Delete(raiz);
        almacen->solo_lectura = true;
        error_definir(error, ERR_JSON, "El journal pendiente no cumple el esquema", "journal");
        return false;
    }
    char *payload = cJSON_PrintUnformatted(payload_item);
    char *evento = cJSON_PrintUnformatted(evento_item);
    const char *tipo = tipo_item->valuestring;
    bool ok = payload != NULL && evento != NULL &&
              aplicar_entidad(almacen, tipo, payload, error) &&
              aplicar_evento(almacen, evento, error);
    cJSON_free(payload);
    cJSON_free(evento);
    if (!ok) {
        cJSON_Delete(raiz);
        almacen->solo_lectura = true;
        return false;
    }

    aplicar_objetivo(&almacen->libros.siguiente_id, leer_objetivo(objetivos, "libros"));
    aplicar_objetivo(&almacen->estudiantes.siguiente_id, leer_objetivo(objetivos, "estudiantes"));
    aplicar_objetivo(&almacen->empleados.siguiente_id, leer_objetivo(objetivos, "empleados"));
    aplicar_objetivo(&almacen->prestamos.siguiente_id, leer_objetivo(objetivos, "prestamos"));
    aplicar_objetivo(&almacen->historial.siguiente_id, leer_objetivo(objetivos, "historial"));
    cJSON_Delete(raiz);

    almacen_recalcular_disponibilidad(almacen);

    bool guardado = false;
    if (strncmp(tipo, "LIBRO_", 6) == 0) {
        guardado = almacen_guardar_libros(almacen, error) &&
                   almacen_guardar_historial(almacen, error);
    } else if (strncmp(tipo, "ESTUDIANTE_", 11) == 0) {
        guardado = almacen_guardar_estudiantes(almacen, error) &&
                   almacen_guardar_historial(almacen, error);
    } else if (strncmp(tipo, "EMPLEADO_", 9) == 0) {
        guardado = almacen_guardar_empleados(almacen, error) &&
                   almacen_guardar_historial(almacen, error);
    } else {
        guardado = almacen_guardar_prestamos(almacen, error) &&
                   almacen_guardar_historial(almacen, error) &&
                   almacen_guardar_libros(almacen, error);
    }
    if (!guardado) {
        almacen->solo_lectura = true;
        return false;
    }
    if (!almacen_cerrar_operacion(almacen, error)) {
        almacen->solo_lectura = true;
        return false;
    }
    return true;
}

bool almacen_crear_respaldo(Almacen *almacen, char *ruta_salida, size_t tam, Error *error) {
    if (almacen->solo_lectura) {
        error_definir(error, ERR_CONFLICTO, "No se puede respaldar en modo de solo lectura", "respaldo");
        return false;
    }
    Error recarga;
    error_limpiar(&recarga);
    if (!journal_recargar(&almacen->journal, &recarga)) {
        error_definir(error, ERR_IO, "No se pudo verificar el journal antes del respaldo", "respaldo");
        return false;
    }
    if (journal_esta_pendiente(&almacen->journal)) {
        if (!almacen_reproducir_journal(almacen, error)) {
            error_definir(error, ERR_CONFLICTO, "El respaldo se bloqueo porque el journal quedo pendiente", "respaldo");
            return false;
        }
    }

    char marca[32];
    char relativo[128];
    char destino[1024];
    marca_tiempo_archivo(marca, sizeof(marca));
    snprintf(relativo, sizeof(relativo), "backups\\respaldo-%s", marca);
    ruta_unir(destino, sizeof(destino), almacen->directorio, relativo);
    if (!directorio_crear(destino, error)) {
        return false;
    }

    const char *archivos[] = {
        NOMBRE_LIBROS, NOMBRE_ESTUDIANTES, NOMBRE_EMPLEADOS,
        NOMBRE_PRESTAMOS, NOMBRE_HISTORIAL, NOMBRE_CONFIGURACION, "journal.json"
    };
    bool ok = true;
    size_t copiados = 0;
    for (size_t i = 0; i < sizeof(archivos) / sizeof(archivos[0]); i++) {
        char origen[1024];
        char copia[1024];
        ruta_unir(origen, sizeof(origen), almacen->directorio, archivos[i]);
        ruta_unir(copia, sizeof(copia), destino, archivos[i]);
        Error copia_error;
        error_limpiar(&copia_error);
        if (!archivo_copiar(origen, copia, &copia_error)) {
            error_definir(error, ERR_IO, "No se pudo copiar un archivo del respaldo", archivos[i]);
            ok = false;
            break;
        }
        copiados++;
        char *texto = NULL;
        Error lectura;
        error_limpiar(&lectura);
        if (!archivo_leer_texto(copia, 64u * 1024u * 1024u, &texto, &lectura) || !json_texto_valido(texto)) {
            mem_liberar(texto);
            error_definir(error, ERR_JSON, "Una copia del respaldo es invalida", archivos[i]);
            ok = false;
            break;
        }
        mem_liberar(texto);
    }
    if (ok) {
        char origen[1024];
        char copia[1024];
        ruta_unir(origen, sizeof(origen), almacen->directorio, "journal.json");
        ruta_unir(copia, sizeof(copia), destino, "journal.json");
        char *texto = NULL;
        Error lectura;
        error_limpiar(&lectura);
        bool pendiente = false;
        if (!archivo_leer_texto(copia, 64u * 1024u, &texto, &lectura) ||
            !journal_validar_documento(texto, &pendiente, &lectura) || pendiente) {
            mem_liberar(texto);
            error_definir(error, ERR_JSON, "El journal del respaldo no esta limpio", "respaldo");
            ok = false;
        } else {
            mem_liberar(texto);
        }
    }
    if (!ok) {
        for (size_t i = 0; i < copiados; i++) {
            char copia[1024];
            ruta_unir(copia, sizeof(copia), destino, archivos[i]);
            archivo_eliminar(copia);
        }
        return false;
    }
    if (ruta_salida != NULL && tam > 0) {
        texto_copiar(ruta_salida, tam, destino);
    }
    return true;
}
