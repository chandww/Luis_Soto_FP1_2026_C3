#include <stdio.h>
#include <string.h>
#include <time.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "app.h"
#include "persistencia/archivo.h"
#include "persistencia/json.h"
#include "util/fechas.h"
#include "util/memoria.h"
#include "util/texto.h"
#include "util/validacion.h"

static int fallos = 0;
static int pruebas = 0;

#define AFIRMAR(condicion, mensaje) \
    do { \
        pruebas++; \
        if (!(condicion)) { \
            printf("FALLO: %s (%s:%d)\n", mensaje, __FILE__, __LINE__); \
            fallos++; \
        } \
    } while (0)

static void limpiar_datos(const char *dir) {
    const char *archivos[] = {
        "libros.json", "libros.json.bak", "estudiantes.json", "estudiantes.json.bak",
        "empleados.json", "empleados.json.bak", "prestamos.json", "prestamos.json.bak",
        "historial.json", "historial.json.bak", "configuracion.json", "configuracion.json.bak",
        "journal.json", "journal.json.bak"
    };
    for (size_t i = 0; i < sizeof(archivos) / sizeof(archivos[0]); i++) {
        char ruta[1024];
        ruta_unir(ruta, sizeof(ruta), dir, archivos[i]);
        archivo_eliminar(ruta);
    }
}

static bool existe_corrupto(const char *dir, const char *nombre) {
    char patron[1200];
    snprintf(patron, sizeof(patron), "%s\\%s.corrupto-*", dir, nombre);
    WIN32_FIND_DATAA datos;
    HANDLE busqueda = FindFirstFileA(patron, &datos);
    if (busqueda == INVALID_HANDLE_VALUE) {
        return false;
    }
    FindClose(busqueda);
    return true;
}

static void llenar_libro(Libro *libro, const char *isbn, const char *titulo, int total) {
    memset(libro, 0, sizeof(*libro));
    texto_copiar(libro->isbn, sizeof(libro->isbn), isbn);
    texto_copiar(libro->titulo, sizeof(libro->titulo), titulo);
    texto_copiar(libro->autor, sizeof(libro->autor), "Autor de prueba");
    texto_copiar(libro->editorial, sizeof(libro->editorial), "Editorial de prueba");
    libro->anio = 2020;
    texto_copiar(libro->categoria, sizeof(libro->categoria), "Pruebas");
    libro->cantidad_total = total;
}

static void prueba_fechas(void) {
    Fecha f;
    Error e;
    error_limpiar(&e);
    AFIRMAR(fecha_parsear("2024-02-29", &f, &e), "2024-02-29 es valida");
    error_limpiar(&e);
    AFIRMAR(!fecha_parsear("2023-02-29", &f, &e), "2023-02-29 es invalida");
    error_limpiar(&e);
    AFIRMAR(!fecha_parsear("2025-04-31", &f, &e), "2025-04-31 es invalida");
    error_limpiar(&e);
    AFIRMAR(!fecha_parsear("2024-2-9", &f, &e), "formato incompleto es invalido");

    Fecha base = {2024, 2, 28};
    Fecha siguiente = fecha_sumar_dias(base, 1);
    AFIRMAR(siguiente.anio == 2024 && siguiente.mes == 2 && siguiente.dia == 29, "28 feb + 1 = 29 feb");
    Fecha marzo = fecha_sumar_dias(base, 2);
    AFIRMAR(marzo.anio == 2024 && marzo.mes == 3 && marzo.dia == 1, "28 feb + 2 = 1 mar");
    AFIRMAR(fecha_diferencia_dias(marzo, base) == 2, "diferencia de 2 dias");
    AFIRMAR(fecha_comparar(base, marzo) < 0, "comparacion de fechas");

    char texto[11];
    fecha_formatear(base, texto, sizeof(texto));
    AFIRMAR(strcmp(texto, "2024-02-28") == 0, "formato YYYY-MM-DD");
}

static void prueba_prestamos_vencidos(void) {
    Fecha hoy = {2026, 12, 5};
    Prestamo prestamo;
    memset(&prestamo, 0, sizeof(prestamo));
    prestamo.estado = PRESTAMO_ACTIVO;

    prestamo.fecha_limite = (Fecha){2026, 12, 1};
    AFIRMAR(app_prestamo_vencido(&prestamo, hoy), "prestamo con limite pasado esta vencido");
    AFIRMAR(app_dias_retraso(&prestamo, hoy) == 4, "retraso de cuatro dias");

    prestamo.fecha_limite = (Fecha){2026, 12, 5};
    AFIRMAR(!app_prestamo_vencido(&prestamo, hoy), "limite de hoy no esta vencido");
    AFIRMAR(app_dias_retraso(&prestamo, hoy) == 0, "sin retraso en la fecha limite");

    prestamo.fecha_limite = (Fecha){2026, 12, 9};
    AFIRMAR(!app_prestamo_vencido(&prestamo, hoy), "limite futuro no esta vencido");
    AFIRMAR(app_dias_retraso(&prestamo, hoy) == 0, "sin retraso con limite futuro");

    prestamo.fecha_limite = (Fecha){2026, 12, 1};
    prestamo.estado = PRESTAMO_DEVUELTO;
    AFIRMAR(!app_prestamo_vencido(&prestamo, hoy), "prestamo devuelto no esta vencido");
}

static void prueba_texto(void) {
    char destino[8];
    AFIRMAR(texto_copiar(destino, sizeof(destino), "abcdef"), "copia corta");
    AFIRMAR(strcmp(destino, "abcdef") == 0, "contenido copiado");
    AFIRMAR(!texto_copiar(destino, 4, "abcdef"), "copia truncada reporta falso");
    AFIRMAR(strcmp(destino, "abc") == 0, "truncado seguro");

    char recorte[] = "   hola mundo   ";
    texto_recortar(recorte);
    AFIRMAR(strcmp(recorte, "hola mundo") == 0, "recorte de espacios");
    AFIRMAR(texto_comparar_ci("Hola", "hOlA"), "comparacion sin mayusculas");
    AFIRMAR(texto_contiene_ci("Sistema Biblioteca", "BIBLIO"), "busqueda parcial");
    AFIRMAR(!texto_contiene_ci("Sistema", "zzz"), "busqueda sin coincidencia");
}

static void prueba_validacion(void) {
    Error e;
    error_limpiar(&e);
    AFIRMAR(validar_isbn("0306406152", &e), "ISBN-10 valido");
    error_limpiar(&e);
    AFIRMAR(validar_isbn("9780306406157", &e), "ISBN-13 valido");
    error_limpiar(&e);
    AFIRMAR(!validar_isbn("9780306406158", &e), "ISBN-13 con digito incorrecto");
    error_limpiar(&e);
    AFIRMAR(validar_correo("ana@example.com", &e), "correo valido");
    error_limpiar(&e);
    AFIRMAR(!validar_correo("ana.example.com", &e), "correo sin arroba");
    error_limpiar(&e);
    AFIRMAR(validar_telefono("809-555-1234", &e), "telefono valido");
    error_limpiar(&e);
    AFIRMAR(!validar_telefono("abc", &e), "telefono invalido");
}

static void prueba_memoria(void) {
    Error e;
    error_limpiar(&e);
    size_t inicial = mem_bloques_activos();
    Vector v;
    AFIRMAR(vector_inicializar(&v, sizeof(int), &e), "vector inicializado");
    for (int i = 0; i < 100; i++) {
        int *valor = (int *)vector_agregar(&v, &e);
        AFIRMAR(valor != NULL, "elemento agregado");
        if (valor != NULL) *valor = i;
    }
    AFIRMAR(v.longitud == 100, "longitud del vector");
    AFIRMAR(v.capacidad >= 100, "crecimiento del vector");
    for (int i = 0; i < 100; i++) {
        int *valor = (int *)vector_obtener(&v, (size_t)i);
        if (valor == NULL || *valor != i) {
            AFIRMAR(0, "contenido del vector");
            break;
        }
    }
    vector_liberar(&v);
    AFIRMAR(mem_bloques_activos() == inicial, "sin bloques activos tras liberar vector");

    Vector desbordado;
    error_limpiar(&e);
    AFIRMAR(vector_inicializar(&desbordado, sizeof(int), &e), "vector de desbordamiento inicializado");
    desbordado.capacidad = (size_t)-1 / sizeof(int) + 1;
    desbordado.longitud = desbordado.capacidad;
    AFIRMAR(vector_agregar(&desbordado, &e) == NULL, "crecimiento con desbordamiento rechazado");
    AFIRMAR(e.codigo == ERR_MEMORIA, "codigo de desbordamiento de memoria");
    vector_liberar(&desbordado);

    error_limpiar(&e);
    int *original = (int *)mem_reservar(sizeof(int), &e);
    AFIRMAR(original != NULL, "bloque original reservado");
    if (original != NULL) {
        *original = 42;
        size_t antes = mem_bloques_activos();
        AFIRMAR(mem_reasignar(original, (size_t)-1, &e) == NULL,
                "reasignacion imposible conserva el bloque original");
        AFIRMAR(e.codigo == ERR_MEMORIA, "codigo de fallo de reasignacion");
        AFIRMAR(*original == 42, "contenido original intacto tras fallo");
        AFIRMAR(mem_bloques_activos() == antes, "tracker conserva el bloque original");
        mem_liberar(original);
    }
    AFIRMAR(mem_bloques_activos() == inicial, "sin bloques activos tras los casos de fallo");
}

static void prueba_json(void) {
    Error e;
    error_limpiar(&e);
    LibroRepo repo;
    libro_repo_inicializar(&repo, &e);
    Libro *libro = libro_repo_agregar(&repo, &e);
    libro->id = 1;
    texto_copiar(libro->isbn, sizeof(libro->isbn), "9780306406157");
    texto_copiar(libro->titulo, sizeof(libro->titulo), "El Quijote");
    texto_copiar(libro->autor, sizeof(libro->autor), "Miguel de Cervantes");
    texto_copiar(libro->editorial, sizeof(libro->editorial), "Editorial");
    libro->anio = 1605;
    texto_copiar(libro->categoria, sizeof(libro->categoria), "Novela");
    libro->cantidad_total = 3;
    libro->cantidad_disponible = 2;
    libro->eliminado = false;
    repo.siguiente_id = 2;

    char *texto = json_libros_a_texto(&repo, &e);
    AFIRMAR(texto != NULL, "serializacion de libros");
    AFIRMAR(json_texto_valido(texto), "JSON de libros valido");
    LibroRepo copia;
    libro_repo_inicializar(&copia, &e);
    AFIRMAR(json_texto_a_libros(texto, &copia, &e), "deserializacion de libros");
    AFIRMAR(copia.libros.longitud == 1, "un libro leido");
    AFIRMAR(copia.siguiente_id == 2, "siguiente_id leido");
    const Libro *leido = (const Libro *)vector_obtener_const(&copia.libros, 0);
    AFIRMAR(leido != NULL && strcmp(leido->titulo, "El Quijote") == 0, "campo leido");
    AFIRMAR(leido != NULL && leido->cantidad_disponible == 2, "disponibilidad leida");
    libro_repo_liberar(&repo);
    libro_repo_liberar(&copia);
    mem_liberar(texto);
}

static void prueba_persistencia_recuperacion(void) {
    const char *temp = getenv("TEMP");
    if (temp == NULL) temp = getenv("TMP");
    if (temp == NULL) temp = "C:\\Windows\\Temp";
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s\\biblio_test_rec_%lu_%llu", temp,
             (unsigned long)GetCurrentProcessId(), (unsigned long long)GetTickCount64());

    Error e;
    error_limpiar(&e);
    App app;
    AFIRMAR(app_iniciar(&app, dir, &e), "recuperacion: aplicacion inicia");
    Libro libro;
    llenar_libro(&libro, "9780306406157", "Libro recuperable", 2);
    AFIRMAR(app_libro_agregar(&app, &libro, &e), "recuperacion: libro inicial registrado");
    app_cerrar(&app);

    char ruta[1024];
    char ruta_bak[1024];
    ruta_unir(ruta, sizeof(ruta), dir, "libros.json");
    ruta_unir(ruta_bak, sizeof(ruta_bak), dir, "libros.json.bak");
    error_limpiar(&e);
    AFIRMAR(archivo_copiar(ruta, ruta_bak, &e), "recuperacion: respaldo valido preparado");
    error_limpiar(&e);
    AFIRMAR(archivo_escribir_atomico(ruta, "{ esto no es json", &e),
            "recuperacion: archivo corrupto escrito");

    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "recuperacion: arranque con archivo corrupto");
    AFIRMAR(app_libros_total(&app) == 1, "recuperacion: libro restaurado desde .bak");
    AFIRMAR(!app_solo_lectura(&app), "recuperacion: almacen operativo tras restaurar");
    AFIRMAR(existe_corrupto(dir, "libros.json"), "recuperacion: archivo corrupto en cuarentena");
    app_cerrar(&app);

    char *texto = NULL;
    error_limpiar(&e);
    AFIRMAR(archivo_leer_texto(ruta, 1024u * 1024u, &texto, &e),
            "bom: libros.json valido se puede leer");
    if (texto != NULL) {
        size_t largo = strlen(texto);
        char *con_bom = (char *)mem_reservar(largo + 4, &e);
        AFIRMAR(con_bom != NULL, "bom: buffer temporal reservado");
        if (con_bom != NULL) {
            con_bom[0] = (char)0xEF;
            con_bom[1] = (char)0xBB;
            con_bom[2] = (char)0xBF;
            memcpy(con_bom + 3, texto, largo + 1);
            error_limpiar(&e);
            AFIRMAR(archivo_escribir_atomico(ruta, con_bom, &e), "bom: archivo con BOM escrito");
            mem_liberar(con_bom);
        }
        mem_liberar(texto);
        texto = NULL;
    }
    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "bom: arranque con archivo UTF-8 con BOM");
    AFIRMAR(app_libros_total(&app) == 1, "bom: libro leido pese al BOM");
    app_cerrar(&app);

    error_limpiar(&e);
    AFIRMAR(archivo_leer_texto(ruta, 1024u * 1024u, &texto, &e), "reparacion: JSON se puede leer");
    LibroRepo repo;
    libro_repo_inicializar(&repo, &e);
    AFIRMAR(texto != NULL && json_texto_a_libros(texto, &repo, &e),
            "reparacion: JSON se puede interpretar");
    mem_liberar(texto);
    texto = NULL;
    repo.siguiente_id = 1;
    Libro *cargado_repo = libro_repo_buscar_id(&repo, 1);
    AFIRMAR(cargado_repo != NULL, "reparacion: libro presente en el JSON");
    if (cargado_repo != NULL) {
        cargado_repo->cantidad_disponible = 99;
        texto = json_libros_a_texto(&repo, &e);
        error_limpiar(&e);
        AFIRMAR(texto != NULL && archivo_escribir_atomico(ruta, texto, &e),
                "reparacion: JSON desincronizado escrito");
        mem_liberar(texto);
        texto = NULL;
    }
    libro_repo_liberar(&repo);

    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "reparacion: arranque con identificadores y disponibilidad alterados");
    const Libro *reparado = app_libro_por_id(&app, 1);
    AFIRMAR(reparado != NULL && reparado->cantidad_disponible == reparado->cantidad_total,
            "reparacion: disponibilidad recalculada desde prestamos");
    Libro segundo;
    llenar_libro(&segundo, "0306406152", "Segundo libro", 1);
    error_limpiar(&e);
    AFIRMAR(app_libro_agregar(&app, &segundo, &e), "reparacion: segundo libro registrado");
    AFIRMAR(app_libro_indice(&app, 1)->id == 2, "reparacion: siguiente_id corregido");
    app_cerrar(&app);

    const char *prestamo_invalido =
        "{\n"
        "  \"version\": 1,\n"
        "  \"siguiente_id\": 2,\n"
        "  \"prestamos\": [{\n"
        "    \"id\": 1,\n"
        "    \"libro_id\": 999,\n"
        "    \"estudiante_id\": 999,\n"
        "    \"empleado_prestamo_id\": 999,\n"
        "    \"fecha_prestamo\": \"2026-01-01\",\n"
        "    \"fecha_limite\": \"2026-01-08\",\n"
        "    \"estado\": \"ACTIVO\",\n"
        "    \"fecha_devolucion\": null,\n"
        "    \"empleado_devolucion_id\": null,\n"
        "    \"es_tardia\": false\n"
        "  }]\n"
        "}\n";
    ruta_unir(ruta, sizeof(ruta), dir, "prestamos.json");
    error_limpiar(&e);
    AFIRMAR(archivo_escribir_atomico(ruta, prestamo_invalido, &e),
            "referencias: prestamo con referencias inexistentes escrito");
    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "referencias: arranque con prestamo invalido");
    AFIRMAR(app_prestamos_total(&app) == 1, "referencias: prestamo cargado para diagnostico");
    AFIRMAR(app_solo_lectura(&app), "referencias: almacen pasa a solo lectura");
    AFIRMAR(strstr(app_advertencia(&app), "referencias") != NULL,
            "referencias: advertencia visible para el usuario");
    app_cerrar(&app);
    limpiar_datos(dir);
}

static void prueba_configuracion(void) {
    const char *temp = getenv("TEMP");
    if (temp == NULL) temp = getenv("TMP");
    if (temp == NULL) temp = "C:\\Windows\\Temp";
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s\\biblio_test_cfg_%lu_%llu", temp,
             (unsigned long)GetCurrentProcessId(), (unsigned long long)GetTickCount64());

    Error e;
    error_limpiar(&e);
    App app;
    AFIRMAR(app_iniciar(&app, dir, &e), "configuracion: aplicacion inicia");
    Configuracion config = *app_configuracion(&app);
    AFIRMAR(config.dias_prestamo == 7, "configuracion: dias por defecto");
    AFIRMAR(config.max_prestamos_estudiante == 3, "configuracion: maximo por defecto");

    config.dias_prestamo = 14;
    config.max_prestamos_estudiante = 5;
    texto_copiar(config.tema, sizeof(config.tema), "oscuro");
    texto_copiar(config.utf8, sizeof(config.utf8), "no");
    config.respaldo_automatico = true;
    error_limpiar(&e);
    AFIRMAR(app_configuracion_actualizar(&app, &config, &e), "configuracion: cambio valido aceptado");
    AFIRMAR(app_configuracion(&app)->dias_prestamo == 14, "configuracion: dias actualizados");

    Configuracion invalida = *app_configuracion(&app);
    invalida.dias_prestamo = 0;
    error_limpiar(&e);
    AFIRMAR(!app_configuracion_actualizar(&app, &invalida, &e), "configuracion: dias fuera de rango rechazados");
    AFIRMAR(e.codigo != ERR_OK, "configuracion: error informado para valor invalido");
    AFIRMAR(app_configuracion(&app)->dias_prestamo == 14, "configuracion: valor anterior conservado");
    app_cerrar(&app);

    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "configuracion: aplicacion reinicia");
    const Configuracion *persistida = app_configuracion(&app);
    AFIRMAR(persistida->dias_prestamo == 14, "configuracion: dias persisten");
    AFIRMAR(persistida->max_prestamos_estudiante == 5, "configuracion: maximo persiste");
    AFIRMAR(strcmp(persistida->tema, "oscuro") == 0, "configuracion: tema persiste");
    AFIRMAR(strcmp(persistida->utf8, "no") == 0, "configuracion: modo de caracteres persiste");
    AFIRMAR(persistida->respaldo_automatico, "configuracion: respaldo automatico persiste");
    app_cerrar(&app);
    limpiar_datos(dir);
}

static void prueba_integracion(void) {
    const char *temp = getenv("TEMP");
    if (temp == NULL) temp = getenv("TMP");
    if (temp == NULL) temp = "C:\\Windows\\Temp";
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s\\biblio_test_%lu", temp, (unsigned long)GetCurrentProcessId());
    limpiar_datos(dir);

    Error e;
    error_limpiar(&e);
    App app;
    AFIRMAR(app_iniciar(&app, dir, &e), "aplicacion inicia");
    if (e.codigo != ERR_OK) printf("  detalle: %s\n", e.mensaje);
    AFIRMAR(app_journal_limpio(&app), "journal limpio al iniciar");
    AFIRMAR(app_libros_total(&app) == 0, "catalogo vacio al iniciar");

    Empleado empleado;
    memset(&empleado, 0, sizeof(empleado));
    texto_copiar(empleado.nombre, sizeof(empleado.nombre), "Ana Perez");
    texto_copiar(empleado.cedula, sizeof(empleado.cedula), "001-1234567-8");
    texto_copiar(empleado.cargo, sizeof(empleado.cargo), "Bibliotecaria");
    texto_copiar(empleado.correo, sizeof(empleado.correo), "ana@example.com");
    texto_copiar(empleado.telefono, sizeof(empleado.telefono), "809-555-1234");
    error_limpiar(&e);
    AFIRMAR(app_empleado_agregar(&app, &empleado, &e), "empleado registrado");
    if (e.codigo != ERR_OK) printf("  detalle: %s\n", e.mensaje);

    Estudiante estudiante;
    memset(&estudiante, 0, sizeof(estudiante));
    texto_copiar(estudiante.matricula, sizeof(estudiante.matricula), "2026-0001");
    texto_copiar(estudiante.nombre, sizeof(estudiante.nombre), "Luis Gomez");
    texto_copiar(estudiante.carrera, sizeof(estudiante.carrera), "Ingenieria de Software");
    texto_copiar(estudiante.correo, sizeof(estudiante.correo), "luis@example.com");
    texto_copiar(estudiante.telefono, sizeof(estudiante.telefono), "809-555-5678");
    error_limpiar(&e);
    AFIRMAR(app_estudiante_agregar(&app, &estudiante, &e), "estudiante registrado");

    Libro libro;
    memset(&libro, 0, sizeof(libro));
    texto_copiar(libro.isbn, sizeof(libro.isbn), "9780306406157");
    texto_copiar(libro.titulo, sizeof(libro.titulo), "El Quijote");
    texto_copiar(libro.autor, sizeof(libro.autor), "Miguel de Cervantes");
    texto_copiar(libro.editorial, sizeof(libro.editorial), "Editorial");
    libro.anio = 1605;
    texto_copiar(libro.categoria, sizeof(libro.categoria), "Novela");
    libro.cantidad_total = 2;
    error_limpiar(&e);
    AFIRMAR(app_libro_agregar(&app, &libro, &e), "libro registrado");
    if (e.codigo != ERR_OK) printf("  detalle: %s\n", e.mensaje);
    AFIRMAR(app_libros_total(&app) == 1, "un libro en catalogo");
    const Libro *guardado = app_libro_por_id(&app, 1);
    AFIRMAR(guardado != NULL && guardado->cantidad_disponible == 2, "disponibilidad inicial igual al total");

    error_limpiar(&e);
    AFIRMAR(!app_libro_agregar(&app, &libro, &e), "ISBN duplicado rechazado");
    AFIRMAR(e.codigo == ERR_DUPLICADO, "codigo de duplicado");

    Libro libro_editado = *app_libro_por_id(&app, 1);
    texto_copiar(libro_editado.editorial, sizeof(libro_editado.editorial), "Editorial Actualizada");
    error_limpiar(&e);
    AFIRMAR(app_libro_modificar(&app, 1, &libro_editado, &e), "libro modificado");
    AFIRMAR(strcmp(app_libro_por_id(&app, 1)->editorial, "Editorial Actualizada") == 0,
            "modificacion de libro aplicada");

    Estudiante estudiante_editado = *app_estudiante_por_id(&app, 1);
    texto_copiar(estudiante_editado.carrera, sizeof(estudiante_editado.carrera),
                 "Ingenieria en Sistemas");
    error_limpiar(&e);
    AFIRMAR(app_estudiante_modificar(&app, 1, &estudiante_editado, &e), "estudiante modificado");
    AFIRMAR(strcmp(app_estudiante_por_id(&app, 1)->carrera, "Ingenieria en Sistemas") == 0,
            "modificacion de estudiante aplicada");

    Empleado empleado_editado = *app_empleado_por_id(&app, 1);
    texto_copiar(empleado_editado.cargo, sizeof(empleado_editado.cargo), "Encargada");
    error_limpiar(&e);
    AFIRMAR(app_empleado_modificar(&app, 1, &empleado_editado, &e), "empleado modificado");
    AFIRMAR(strcmp(app_empleado_por_id(&app, 1)->cargo, "Encargada") == 0,
            "modificacion de empleado aplicada");

    char ruta_libros[1024];
    ruta_unir(ruta_libros, sizeof(ruta_libros), dir, "libros.json");
    AFIRMAR(archivo_existe(ruta_libros), "archivo libros.json creado");
    char *contenido = NULL;
    error_limpiar(&e);
    AFIRMAR(archivo_leer_texto(ruta_libros, 1024u * 1024u, &contenido, &e), "libros.json se puede leer");
    AFIRMAR(contenido != NULL && json_texto_valido(contenido), "libros.json es JSON valido");
    mem_liberar(contenido);

    Fecha hoy = fecha_hoy();
    Fecha limite = fecha_sumar_dias(hoy, 7);
    error_limpiar(&e);
    AFIRMAR(app_prestamo_crear(&app, 1, 1, 1, hoy, limite, &e), "prestamo registrado");
    if (e.codigo != ERR_OK) printf("  detalle: %s\n", e.mensaje);
    AFIRMAR(app_prestamos_activos(&app) == 1, "un prestamo activo");
    AFIRMAR(app_libro_por_id(&app, 1)->cantidad_disponible == 1, "disponibilidad descontada");
    int prestamo_id = app_prestamo_indice(&app, 0)->id;

    error_limpiar(&e);
    AFIRMAR(!app_libro_baja(&app, 1, &e), "baja de libro bloqueada por prestamo activo");
    AFIRMAR(e.codigo == ERR_CONFLICTO, "codigo de conflicto al dar de baja libro");
    error_limpiar(&e);
    AFIRMAR(!app_estudiante_baja(&app, 1, &e), "baja de estudiante bloqueada por prestamo activo");
    AFIRMAR(e.codigo == ERR_CONFLICTO, "codigo de conflicto al dar de baja estudiante");
    error_limpiar(&e);
    AFIRMAR(!app_empleado_baja(&app, 1, &e), "baja de empleado bloqueada por prestamo activo");
    AFIRMAR(e.codigo == ERR_CONFLICTO, "codigo de conflicto al dar de baja empleado");

    app_cerrar(&app);
    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "aplicacion reinicia");
    AFIRMAR(app_prestamos_activos(&app) == 1, "prestamo persiste");
    AFIRMAR(app_libro_por_id(&app, 1)->cantidad_disponible == 1, "disponibilidad persiste");
    AFIRMAR(app_journal_limpio(&app), "journal limpio tras reinicio");

    error_limpiar(&e);
    AFIRMAR(app_prestamo_devolver(&app, prestamo_id, 1, hoy, &e), "devolucion registrada");
    if (e.codigo != ERR_OK) printf("  detalle: %s\n", e.mensaje);
    AFIRMAR(app_prestamos_activos(&app) == 0, "sin prestamos activos");
    AFIRMAR(app_libro_por_id(&app, 1)->cantidad_disponible == 2, "disponibilidad restaurada");
    AFIRMAR(app_historial_total(&app) >= 5, "eventos de auditoria registrados");

    error_limpiar(&e);
    AFIRMAR(!app_prestamo_devolver(&app, prestamo_id, 1, hoy, &e), "devolucion duplicada rechazada");

    error_limpiar(&e);
    AFIRMAR(app_libro_baja(&app, 1, &e), "baja logica de libro sin prestamos activos");
    AFIRMAR(app_libros_operativos(&app) == 0, "libro dado de baja excluido de operativos");
    AFIRMAR(app_libro_por_id(&app, 1) != NULL && app_libro_por_id(&app, 1)->eliminado,
            "libro conserva registro y marca de baja");
    error_limpiar(&e);
    AFIRMAR(!app_libro_baja(&app, 1, &e), "segunda baja del mismo libro rechazada");

    app_cerrar(&app);
    error_limpiar(&e);
    AFIRMAR(app_iniciar(&app, dir, &e), "tercer arranque");
    AFIRMAR(app_prestamo_por_id(&app, prestamo_id)->estado == PRESTAMO_DEVUELTO, "devolucion persiste");
    AFIRMAR(app_libro_por_id(&app, 1)->cantidad_disponible == 2, "disponibilidad final correcta");
    AFIRMAR(app_libro_por_id(&app, 1)->eliminado, "baja logica persiste tras reinicio");

    char respaldo[1024];
    error_limpiar(&e);
    AFIRMAR(app_respaldo_crear(&app, respaldo, sizeof(respaldo), &e), "respaldo manual creado");
    AFIRMAR(directorio_existe(respaldo), "directorio de respaldo existe");
    if (e.codigo != ERR_OK) printf("  detalle: %s (sistema %lu)\n", e.mensaje, e.sistema);

    app_cerrar(&app);
    AFIRMAR(mem_bloques_activos() == 0, "cero bloques de memoria activos al finalizar");
}

int main(void) {
    printf("== Pruebas del Sistema de Biblioteca ==\n");
    prueba_fechas();
    prueba_prestamos_vencidos();
    prueba_texto();
    prueba_validacion();
    prueba_memoria();
    prueba_json();
    prueba_persistencia_recuperacion();
    prueba_configuracion();
    prueba_integracion();
    printf("\nPruebas ejecutadas: %d, fallos: %d\n", pruebas, fallos);
    if (mem_bloques_activos() != 0) {
        printf("Fugas de memoria detectadas:\n");
        mem_informe(stdout);
    }
    return fallos == 0 ? 0 : 1;
}
