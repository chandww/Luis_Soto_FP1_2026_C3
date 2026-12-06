#include "pantallas.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/memoria.h"
#include "util/texto.h"

/* ------------------------------------------------------------------ */
/* Utilidades comunes de pantallas                                     */
/* ------------------------------------------------------------------ */

static int fila_datos_inicio(void) {
    return 8;
}

static int filas_por_pagina(const Interfaz *ui) {
    int filas = ui->consola.alto - 11;
    return filas < 1 ? 1 : filas;
}

static void campo(char *linea, size_t tam, const char *valor, size_t columnas) {
    char recortado[512];
    ui_recortar(valor == NULL ? "" : valor, recortado, sizeof(recortado), columnas);
    size_t largo = strlen(linea);
    if (largo + 1 < tam) {
        size_t disponible = tam - largo - 1;
        size_t copiar = strlen(recortado);
        if (copiar > disponible) {
            copiar = disponible;
            while (copiar > 0 && ((unsigned char)recortado[copiar] & 0xC0) == 0x80) {
                copiar--;
            }
        }
        memcpy(linea + largo, recortado, copiar);
        linea[largo + copiar] = '\0';
    }
    size_t visibles = ui_ancho_visible(linea + (largo < tam ? largo : tam - 1));
    while (visibles < columnas && strlen(linea) + 1 < tam) {
        strcat(linea, " ");
        visibles++;
    }
}

static void dibujar_fila(Interfaz *ui, int fila, const char *texto, bool seleccionado) {
    char linea[1200];
    snprintf(linea, sizeof(linea), "%s%s", seleccionado ? "> " : "  ", texto);
    consola_texto_color(&ui->consola, 1, fila, linea,
                        seleccionado ? COLOR_DESTACADO : COLOR_NORMAL);
}

static void dibujar_cabecera_tabla(Interfaz *ui, const char *cabecera) {
    consola_texto_color(&ui->consola, 3, 6, cabecera, COLOR_TITULO);
    consola_separador(&ui->consola, 1, 7, ui->consola.ancho - 2);
}

static const char *mostrar_defecto(const char *valor) {
    static char buffer[64];
    if (valor == NULL || valor[0] == '\0') {
        return NULL;
    }
    ui_recortar(valor, buffer, sizeof(buffer), 40);
    return buffer;
}

static void pedir_filtro(Interfaz *ui, char *filtro, size_t tam, const char *etiqueta) {
    char temporal[256];
    if (consola_linea_defecto(&ui->consola, 3, 5, etiqueta, temporal, sizeof(temporal),
                              mostrar_defecto(filtro))) {
        texto_copiar(filtro, tam, temporal);
    }
}

static void navegar_lista(int tecla, size_t *seleccion, size_t total, int por_pagina) {
    if (total == 0) {
        *seleccion = 0;
        return;
    }
    switch (tecla) {
        case TECLA_ARRIBA:
            if (*seleccion > 0) (*seleccion)--;
            break;
        case TECLA_ABAJO:
            if (*seleccion + 1 < total) (*seleccion)++;
            break;
        case TECLA_INICIO:
            *seleccion = 0;
            break;
        case TECLA_FIN:
            *seleccion = total - 1;
            break;
        case TECLA_REPAG:
            if (*seleccion >= (size_t)por_pagina) {
                *seleccion -= (size_t)por_pagina;
            } else {
                *seleccion = 0;
            }
            break;
        case TECLA_AVPAG:
            *seleccion += (size_t)por_pagina;
            if (*seleccion >= total) *seleccion = total - 1;
            break;
        default:
            break;
    }
}

static bool leer_identificador(Interfaz *ui, int *fila, const char *etiqueta, int *valor) {
    for (;;) {
        char texto[32];
        char defecto[24];
        defecto[0] = '\0';
        if (*valor > 0) {
            snprintf(defecto, sizeof(defecto), "%d", *valor);
        }
        if (!consola_linea_defecto(&ui->consola, 3, *fila, etiqueta, texto, sizeof(texto),
                                   defecto[0] == '\0' ? NULL : defecto)) {
            return false;
        }
        if (texto[0] == '\0') {
            ui_mensaje(ui, "Debe indicar un identificador valido", COLOR_ERROR);
            continue;
        }
        char *fin = NULL;
        long numero = strtol(texto, &fin, 10);
        if (fin != NULL && *fin == '\0' && fin != texto && numero > 0 && numero <= 100000000L) {
            *valor = (int)numero;
            (*fila)++;
            return true;
        }
        ui_mensaje(ui, "Identificador invalido", COLOR_ERROR);
    }
}

static void dibujar_resumen(Interfaz *ui, const char *filtro, size_t total,
                            size_t pagina, size_t paginas, const char *extra) {
    char resumen[400];
    snprintf(resumen, sizeof(resumen), "Filtro: %s  |  Registros: %zu  |  Pagina %zu/%zu%s",
             filtro != NULL && filtro[0] != '\0' ? filtro : "(todos)",
             total, pagina + 1, paginas, extra == NULL ? "" : extra);
    consola_texto_color(&ui->consola, 2, 5, resumen, COLOR_TENUE);
}

/* ------------------------------------------------------------------ */
/* Panel principal                                                     */
/* ------------------------------------------------------------------ */

static void resumen_panel(Interfaz *ui) {
    size_t libros = 0, ejemplares = 0, disponibles = 0;
    size_t estudiantes = 0, empleados = 0, activos = 0, vencidos = 0;
    Fecha hoy = fecha_hoy();

    for (size_t i = 0; i < app_libros_total(ui->app); i++) {
        const Libro *l = app_libro_indice(ui->app, i);
        if (l->eliminado) continue;
        libros++;
        ejemplares += (size_t)l->cantidad_total;
        disponibles += (size_t)l->cantidad_disponible;
    }
    for (size_t i = 0; i < app_estudiantes_total(ui->app); i++) {
        if (!app_estudiante_indice(ui->app, i)->eliminado) estudiantes++;
    }
    for (size_t i = 0; i < app_empleados_total(ui->app); i++) {
        if (!app_empleado_indice(ui->app, i)->eliminado) empleados++;
    }
    for (size_t i = 0; i < app_prestamos_total(ui->app); i++) {
        const Prestamo *p = app_prestamo_indice(ui->app, i);
        if (p->estado != PRESTAMO_ACTIVO) continue;
        activos++;
        if (app_prestamo_vencido(p, hoy)) vencidos++;
    }

    int fila = 7;
    char linea[220];
    consola_texto_color(&ui->consola, 4, fila++, "Resumen general", COLOR_TITULO);
    consola_separador(&ui->consola, 3, fila++, 60);
    snprintf(linea, sizeof(linea), "Libros activos:            %zu", libros);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Ejemplares totales:        %zu", ejemplares);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Ejemplares disponibles:    %zu", disponibles);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Estudiantes activos:       %zu", estudiantes);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Empleados activos:         %zu", empleados);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Prestamos activos:         %zu", activos);
    consola_texto(&ui->consola, 4, fila++, linea);
    snprintf(linea, sizeof(linea), "Prestamos vencidos:        %zu", vencidos);
    consola_texto_color(&ui->consola, 4, fila++, linea,
                        vencidos > 0 ? COLOR_ERROR : COLOR_NORMAL);
    fila++;
    if (vencidos > 0) {
        snprintf(linea, sizeof(linea), "ALERTA: %zu prestamo(s) vencido(s). Pulse V para verlos.",
                 vencidos);
        consola_texto_color(&ui->consola, 4, fila++, linea, COLOR_AVISO);
    } else {
        consola_texto_color(&ui->consola, 4, fila++, "Sin prestamos vencidos.", COLOR_DESTACADO);
    }
    if (libros == 0 && estudiantes == 0) {
        consola_texto_color(&ui->consola, 4, fila + 1,
                            "Comience registrando libros, estudiantes y empleados.", COLOR_TENUE);
    }
    if (app_advertencia(ui->app)[0] != '\0') {
        consola_texto_color(&ui->consola, 4, fila + 3, app_advertencia(ui->app), COLOR_AVISO);
    }
}

void pantalla_panel(Interfaz *ui) {
    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        ui_encabezado(ui, "Inicio > Panel principal", "Panel principal");
        resumen_panel(ui);
        ui_pie(ui, "V: vencidos  L: libros  E: estudiantes  P: prestamos  Esc: volver");
        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC || tecla == TECLA_ENTER || tecla == 'q') {
            return;
        }
        if (tecla == 'v') {
            pantalla_reporte_vencidos(ui);
        } else if (tecla == 'l') {
            pantalla_libros(ui);
        } else if (tecla == 'e') {
            pantalla_estudiantes(ui);
        } else if (tecla == 'p') {
            pantalla_prestamos(ui);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Libros                                                              */
/* ------------------------------------------------------------------ */

static bool libro_coincide(const Libro *libro, const char *filtro) {
    if (filtro == NULL || filtro[0] == '\0') return true;
    return texto_contiene_ci(libro->titulo, filtro) ||
           texto_contiene_ci(libro->autor, filtro) ||
           texto_contiene_ci(libro->isbn, filtro) ||
           texto_contiene_ci(libro->categoria, filtro) ||
           texto_contiene_ci(libro->editorial, filtro);
}

static size_t indices_libros(const App *app, const char *filtro, bool incluir_baja,
                             int *destino, size_t maximo) {
    size_t total = 0;
    for (size_t i = 0; i < app_libros_total(app) && total < maximo; i++) {
        const Libro *libro = app_libro_indice(app, i);
        if (!incluir_baja && libro->eliminado) continue;
        if (!libro_coincide(libro, filtro)) continue;
        destino[total++] = (int)i;
    }
    return total;
}

static void formulario_libro(Interfaz *ui, int id) {
    const Libro *existente = id > 0 ? app_libro_por_id(ui->app, id) : NULL;
    Libro libro;
    memset(&libro, 0, sizeof(libro));
    if (existente != NULL) {
        libro = *existente;
    } else {
        libro.anio = 2024;
        libro.cantidad_total = 1;
    }

    for (;;) {
        ui_encabezado(ui, "Inicio > Libros > Formulario",
                      existente != NULL ? "Modificar libro" : "Registrar libro");
        int fila = 7;
        consola_texto(&ui->consola, 3, fila++,
                      "Los campos marcados con * son obligatorios. Esc cancela la captura.");
        fila = 8;
        if (!ui_leer_texto(ui, &fila, "ISBN *", libro.isbn, sizeof(libro.isbn),
                           mostrar_defecto(libro.isbn))) return;
        if (!ui_leer_texto(ui, &fila, "Titulo *", libro.titulo, sizeof(libro.titulo),
                           mostrar_defecto(libro.titulo))) return;
        if (!ui_leer_texto(ui, &fila, "Autor *", libro.autor, sizeof(libro.autor),
                           mostrar_defecto(libro.autor))) return;
        if (!ui_leer_texto(ui, &fila, "Editorial *", libro.editorial, sizeof(libro.editorial),
                           mostrar_defecto(libro.editorial))) return;
        if (!ui_leer_entero(ui, &fila, "Anio de publicacion *", &libro.anio,
                            libro.anio > 0 ? libro.anio : 2024, 1000, 2100)) return;
        if (!ui_leer_texto(ui, &fila, "Categoria *", libro.categoria, sizeof(libro.categoria),
                           mostrar_defecto(libro.categoria))) return;
        if (!ui_leer_entero(ui, &fila, "Cantidad total de ejemplares *", &libro.cantidad_total,
                            libro.cantidad_total > 0 ? libro.cantidad_total : 1, 1, 100000)) return;
        if (existente != NULL) {
            char nota[160];
            snprintf(nota, sizeof(nota), "Prestamos activos de este libro: %d",
                     app_prestamos_activos_por_libro(ui->app, id));
            consola_texto_color(&ui->consola, 3, fila + 1, nota, COLOR_TENUE);
        }
        ui_pie(ui, "Enter: guardar  Esc: cancelar");

        Error error;
        error_limpiar(&error);
        bool ok = existente != NULL
                      ? app_libro_modificar(ui->app, id, &libro, &error)
                      : app_libro_agregar(ui->app, &libro, &error);
        if (ok) {
            ui_exito(ui, existente != NULL ? "Libro modificado correctamente"
                                           : "Libro registrado correctamente");
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
    }
}

void pantalla_libros(Interfaz *ui) {
    char filtro[121] = "";
    bool incluir_baja = false;
    size_t seleccion = 0;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_libros_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Libros", "Catalogo de libros");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = indices_libros(ui->app, filtro, incluir_baja, indices, capacidad);
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, "Inicio > Libros", "Catalogo de libros");
        dibujar_resumen(ui, filtro, total, pagina, paginas,
                        incluir_baja ? "  [incluye bajas]" : "");
        dibujar_cabecera_tabla(ui, "ID   ISBN            TITULO                              AUTOR                    CATEGORIA        DISP.");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay libros que coincidan. Pulse N para registrar uno.",
                                COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const Libro *libro = app_libro_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                linea[0] = '\0';
                char numero[16];
                snprintf(numero, sizeof(numero), "%d", libro->id);
                campo(linea, sizeof(linea), numero, 5);
                campo(linea, sizeof(linea), libro->isbn, 15);
                campo(linea, sizeof(linea), libro->titulo, 35);
                campo(linea, sizeof(linea), libro->autor, 24);
                campo(linea, sizeof(linea), libro->categoria, 16);
                char disponibilidad[24];
                snprintf(disponibilidad, sizeof(disponibilidad), "%d/%d",
                         libro->cantidad_disponible, libro->cantidad_total);
                campo(linea, sizeof(linea), disponibilidad, 7);
                if (libro->eliminado) {
                    strncat(linea, " BAJA", sizeof(linea) - strlen(linea) - 1);
                }
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  Enter/E: editar  N: nuevo  B: baja  /: buscar  C: limpiar  T: bajas  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == 'n') {
            mem_liberar(indices);
            formulario_libro(ui, 0);
            continue;
        }
        if (tecla == 't') {
            incluir_baja = !incluir_baja;
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro), "Buscar libro por titulo, autor, ISBN o categoria");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if ((tecla == TECLA_ENTER || tecla == 'e') && total > 0) {
            const Libro *libro = app_libro_indice(ui->app, indices[seleccion]);
            int id = libro->id;
            mem_liberar(indices);
            formulario_libro(ui, id);
            continue;
        }
        if (tecla == 'b' && total > 0) {
            const Libro *libro = app_libro_indice(ui->app, indices[seleccion]);
            int id = libro->id;
            if (libro->eliminado) {
                ui_aviso(ui, "El libro ya esta dado de baja.");
                ui_esperar(ui);
            } else {
                char pregunta[260];
                snprintf(pregunta, sizeof(pregunta), "Dar de baja el libro %d \"%s\"?", id,
                         libro->titulo);
                if (ui_confirmar(ui, pregunta)) {
                    Error baja;
                    error_limpiar(&baja);
                    if (app_libro_baja(ui->app, id, &baja)) {
                        ui_exito(ui, "Libro dado de baja.");
                    } else {
                        ui_error(ui, &baja);
                    }
                    ui_esperar(ui);
                }
            }
            mem_liberar(indices);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

/* ------------------------------------------------------------------ */
/* Estudiantes                                                         */
/* ------------------------------------------------------------------ */

static bool estudiante_coincide(const Estudiante *estudiante, const char *filtro) {
    if (filtro == NULL || filtro[0] == '\0') return true;
    return texto_contiene_ci(estudiante->nombre, filtro) ||
           texto_contiene_ci(estudiante->matricula, filtro) ||
           texto_contiene_ci(estudiante->carrera, filtro) ||
           texto_contiene_ci(estudiante->correo, filtro);
}

static size_t indices_estudiantes(const App *app, const char *filtro, bool incluir_baja,
                                  int *destino, size_t maximo) {
    size_t total = 0;
    for (size_t i = 0; i < app_estudiantes_total(app) && total < maximo; i++) {
        const Estudiante *e = app_estudiante_indice(app, i);
        if (!incluir_baja && e->eliminado) continue;
        if (!estudiante_coincide(e, filtro)) continue;
        destino[total++] = (int)i;
    }
    return total;
}

static void formulario_estudiante(Interfaz *ui, int id) {
    const Estudiante *existente = id > 0 ? app_estudiante_por_id(ui->app, id) : NULL;
    Estudiante estudiante;
    memset(&estudiante, 0, sizeof(estudiante));
    if (existente != NULL) {
        estudiante = *existente;
    }

    for (;;) {
        ui_encabezado(ui, "Inicio > Estudiantes > Formulario",
                      existente != NULL ? "Modificar estudiante" : "Registrar estudiante");
        int fila = 8;
        consola_texto(&ui->consola, 3, 7,
                      "Los campos marcados con * son obligatorios. Esc cancela la captura.");
        if (!ui_leer_texto(ui, &fila, "Matricula *", estudiante.matricula,
                           sizeof(estudiante.matricula), mostrar_defecto(estudiante.matricula))) return;
        if (!ui_leer_texto(ui, &fila, "Nombre completo *", estudiante.nombre,
                           sizeof(estudiante.nombre), mostrar_defecto(estudiante.nombre))) return;
        if (!ui_leer_texto(ui, &fila, "Carrera *", estudiante.carrera,
                           sizeof(estudiante.carrera), mostrar_defecto(estudiante.carrera))) return;
        if (!ui_leer_texto(ui, &fila, "Correo electronico *", estudiante.correo,
                           sizeof(estudiante.correo), mostrar_defecto(estudiante.correo))) return;
        if (!ui_leer_texto(ui, &fila, "Telefono *", estudiante.telefono,
                           sizeof(estudiante.telefono), mostrar_defecto(estudiante.telefono))) return;
        if (existente != NULL) {
            char nota[160];
            snprintf(nota, sizeof(nota), "Prestamos activos de este estudiante: %d",
                     app_prestamos_activos_por_estudiante(ui->app, id));
            consola_texto_color(&ui->consola, 3, fila + 1, nota, COLOR_TENUE);
        }
        ui_pie(ui, "Enter: guardar  Esc: cancelar");

        Error error;
        error_limpiar(&error);
        bool ok = existente != NULL
                      ? app_estudiante_modificar(ui->app, id, &estudiante, &error)
                      : app_estudiante_agregar(ui->app, &estudiante, &error);
        if (ok) {
            ui_exito(ui, existente != NULL ? "Estudiante modificado correctamente"
                                           : "Estudiante registrado correctamente");
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
    }
}

void pantalla_estudiantes(Interfaz *ui) {
    char filtro[121] = "";
    bool incluir_baja = false;
    size_t seleccion = 0;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_estudiantes_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Estudiantes", "Gestion de estudiantes");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = indices_estudiantes(ui->app, filtro, incluir_baja, indices, capacidad);
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, "Inicio > Estudiantes", "Gestion de estudiantes");
        dibujar_resumen(ui, filtro, total, pagina, paginas,
                        incluir_baja ? "  [incluye bajas]" : "");
        dibujar_cabecera_tabla(ui, "ID   MATRICULA       NOMBRE                                  CARRERA                  TELEFONO");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay estudiantes que coincidan. Pulse N para registrar uno.",
                                COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const Estudiante *e = app_estudiante_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                linea[0] = '\0';
                char numero[16];
                snprintf(numero, sizeof(numero), "%d", e->id);
                campo(linea, sizeof(linea), numero, 5);
                campo(linea, sizeof(linea), e->matricula, 15);
                campo(linea, sizeof(linea), e->nombre, 39);
                campo(linea, sizeof(linea), e->carrera, 24);
                campo(linea, sizeof(linea), e->telefono, 16);
                if (e->eliminado) {
                    strncat(linea, " BAJA", sizeof(linea) - strlen(linea) - 1);
                }
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  Enter/E: editar  N: nuevo  B: baja  /: buscar  C: limpiar  T: bajas  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == 'n') {
            mem_liberar(indices);
            formulario_estudiante(ui, 0);
            continue;
        }
        if (tecla == 't') {
            incluir_baja = !incluir_baja;
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro),
                         "Buscar estudiante por nombre, matricula, carrera o correo");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if ((tecla == TECLA_ENTER || tecla == 'e') && total > 0) {
            const Estudiante *e = app_estudiante_indice(ui->app, indices[seleccion]);
            int id = e->id;
            mem_liberar(indices);
            formulario_estudiante(ui, id);
            continue;
        }
        if (tecla == 'b' && total > 0) {
            const Estudiante *e = app_estudiante_indice(ui->app, indices[seleccion]);
            int id = e->id;
            if (e->eliminado) {
                ui_aviso(ui, "El estudiante ya esta dado de baja.");
                ui_esperar(ui);
            } else {
                char pregunta[260];
                snprintf(pregunta, sizeof(pregunta), "Dar de baja al estudiante %d \"%s\"?", id,
                         e->nombre);
                if (ui_confirmar(ui, pregunta)) {
                    Error baja;
                    error_limpiar(&baja);
                    if (app_estudiante_baja(ui->app, id, &baja)) {
                        ui_exito(ui, "Estudiante dado de baja.");
                    } else {
                        ui_error(ui, &baja);
                    }
                    ui_esperar(ui);
                }
            }
            mem_liberar(indices);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

/* ------------------------------------------------------------------ */
/* Empleados                                                           */
/* ------------------------------------------------------------------ */

static bool empleado_coincide(const Empleado *empleado, const char *filtro) {
    if (filtro == NULL || filtro[0] == '\0') return true;
    return texto_contiene_ci(empleado->nombre, filtro) ||
           texto_contiene_ci(empleado->cedula, filtro) ||
           texto_contiene_ci(empleado->cargo, filtro) ||
           texto_contiene_ci(empleado->correo, filtro);
}

static size_t indices_empleados(const App *app, const char *filtro, bool incluir_baja,
                                int *destino, size_t maximo) {
    size_t total = 0;
    for (size_t i = 0; i < app_empleados_total(app) && total < maximo; i++) {
        const Empleado *e = app_empleado_indice(app, i);
        if (!incluir_baja && e->eliminado) continue;
        if (!empleado_coincide(e, filtro)) continue;
        destino[total++] = (int)i;
    }
    return total;
}

static void formulario_empleado(Interfaz *ui, int id) {
    const Empleado *existente = id > 0 ? app_empleado_por_id(ui->app, id) : NULL;
    Empleado empleado;
    memset(&empleado, 0, sizeof(empleado));
    if (existente != NULL) {
        empleado = *existente;
    }

    for (;;) {
        ui_encabezado(ui, "Inicio > Empleados > Formulario",
                      existente != NULL ? "Modificar empleado" : "Registrar empleado");
        int fila = 8;
        consola_texto(&ui->consola, 3, 7,
                      "Los campos marcados con * son obligatorios. Esc cancela la captura.");
        if (!ui_leer_texto(ui, &fila, "Nombre completo *", empleado.nombre,
                           sizeof(empleado.nombre), mostrar_defecto(empleado.nombre))) return;
        if (!ui_leer_texto(ui, &fila, "Cedula *", empleado.cedula, sizeof(empleado.cedula),
                           mostrar_defecto(empleado.cedula))) return;
        if (!ui_leer_texto(ui, &fila, "Cargo *", empleado.cargo, sizeof(empleado.cargo),
                           mostrar_defecto(empleado.cargo))) return;
        if (!ui_leer_texto(ui, &fila, "Correo electronico *", empleado.correo,
                           sizeof(empleado.correo), mostrar_defecto(empleado.correo))) return;
        if (!ui_leer_texto(ui, &fila, "Telefono *", empleado.telefono,
                           sizeof(empleado.telefono), mostrar_defecto(empleado.telefono))) return;
        ui_pie(ui, "Enter: guardar  Esc: cancelar");

        Error error;
        error_limpiar(&error);
        bool ok = existente != NULL
                      ? app_empleado_modificar(ui->app, id, &empleado, &error)
                      : app_empleado_agregar(ui->app, &empleado, &error);
        if (ok) {
            ui_exito(ui, existente != NULL ? "Empleado modificado correctamente"
                                           : "Empleado registrado correctamente");
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
    }
}

void pantalla_empleados(Interfaz *ui) {
    char filtro[121] = "";
    bool incluir_baja = false;
    size_t seleccion = 0;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_empleados_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Empleados", "Gestion de empleados");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = indices_empleados(ui->app, filtro, incluir_baja, indices, capacidad);
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, "Inicio > Empleados", "Gestion de empleados");
        dibujar_resumen(ui, filtro, total, pagina, paginas,
                        incluir_baja ? "  [incluye bajas]" : "");
        dibujar_cabecera_tabla(ui, "ID   CEDULA          NOMBRE                                  CARGO                    TELEFONO");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay empleados que coincidan. Pulse N para registrar uno.",
                                COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const Empleado *e = app_empleado_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                linea[0] = '\0';
                char numero[16];
                snprintf(numero, sizeof(numero), "%d", e->id);
                campo(linea, sizeof(linea), numero, 5);
                campo(linea, sizeof(linea), e->cedula, 15);
                campo(linea, sizeof(linea), e->nombre, 39);
                campo(linea, sizeof(linea), e->cargo, 24);
                campo(linea, sizeof(linea), e->telefono, 16);
                if (e->eliminado) {
                    strncat(linea, " BAJA", sizeof(linea) - strlen(linea) - 1);
                }
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  Enter/E: editar  N: nuevo  B: baja  /: buscar  C: limpiar  T: bajas  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == 'n') {
            mem_liberar(indices);
            formulario_empleado(ui, 0);
            continue;
        }
        if (tecla == 't') {
            incluir_baja = !incluir_baja;
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro),
                         "Buscar empleado por nombre, cedula, cargo o correo");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if ((tecla == TECLA_ENTER || tecla == 'e') && total > 0) {
            const Empleado *e = app_empleado_indice(ui->app, indices[seleccion]);
            int id = e->id;
            mem_liberar(indices);
            formulario_empleado(ui, id);
            continue;
        }
        if (tecla == 'b' && total > 0) {
            const Empleado *e = app_empleado_indice(ui->app, indices[seleccion]);
            int id = e->id;
            if (e->eliminado) {
                ui_aviso(ui, "El empleado ya esta dado de baja.");
                ui_esperar(ui);
            } else {
                char pregunta[260];
                snprintf(pregunta, sizeof(pregunta), "Dar de baja al empleado %d \"%s\"?", id,
                         e->nombre);
                if (ui_confirmar(ui, pregunta)) {
                    Error baja;
                    error_limpiar(&baja);
                    if (app_empleado_baja(ui->app, id, &baja)) {
                        ui_exito(ui, "Empleado dado de baja.");
                    } else {
                        ui_error(ui, &baja);
                    }
                    ui_esperar(ui);
                }
            }
            mem_liberar(indices);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

/* ------------------------------------------------------------------ */
/* Prestamos y devoluciones                                            */
/* ------------------------------------------------------------------ */

static const char *texto_libro(const App *app, int id) {
    const Libro *libro = app_libro_por_id(app, id);
    return libro == NULL ? "(libro desconocido)" : libro->titulo;
}

static const char *texto_estudiante(const App *app, int id) {
    const Estudiante *estudiante = app_estudiante_por_id(app, id);
    return estudiante == NULL ? "(estudiante desconocido)" : estudiante->nombre;
}

static const char *texto_empleado(const App *app, int id) {
    const Empleado *empleado = app_empleado_por_id(app, id);
    return empleado == NULL ? "(empleado desconocido)" : empleado->nombre;
}

static void fila_prestamo(char *linea, size_t tam, const App *app, const Prestamo *p,
                          bool mostrar_retraso) {
    linea[0] = '\0';
    char numero[16];
    snprintf(numero, sizeof(numero), "%d", p->id);
    campo(linea, tam, numero, 5);
    campo(linea, tam, texto_libro(app, p->libro_id), 30);
    campo(linea, tam, texto_estudiante(app, p->estudiante_id), 26);
    char fecha[12];
    fecha_formatear(p->fecha_prestamo, fecha, sizeof(fecha));
    campo(linea, tam, fecha, 11);
    fecha_formatear(p->fecha_limite, fecha, sizeof(fecha));
    campo(linea, tam, fecha, 11);
    if (mostrar_retraso) {
        char retraso[24];
        snprintf(retraso, sizeof(retraso), "%d dia(s)", app_dias_retraso(p, fecha_hoy()));
        campo(linea, tam, retraso, 10);
    } else {
        campo(linea, tam, p->estado == PRESTAMO_ACTIVO ? "ACTIVO" : "DEVUELTO", 10);
    }
}

static void dibujar_referencias_prestamo(Interfaz *ui) {
    Consola *c = &ui->consola;
    int limite = c->alto - 17;
    if (limite < 3) limite = 3;
    if (limite > 10) limite = 10;
    int columna_estudiantes = c->ancho / 2;
    int ancho_columna = columna_estudiantes - 5;

    consola_texto_color(c, 3, 13, "Libros disponibles", COLOR_TITULO);
    consola_texto_color(c, columna_estudiantes, 13, "Estudiantes activos", COLOR_TITULO);

    int fila = 14;
    int mostrados = 0;
    for (size_t i = 0; i < app_libros_total(ui->app) && mostrados < limite; i++) {
        const Libro *l = app_libro_indice(ui->app, i);
        if (l->eliminado || l->cantidad_disponible <= 0) continue;
        char linea[300];
        snprintf(linea, sizeof(linea), "L#%d %s (disp. %d)", l->id, l->titulo,
                 l->cantidad_disponible);
        char recortado[200];
        ui_recortar(linea, recortado, sizeof(recortado), (size_t)ancho_columna);
        consola_texto(c, 4, fila++, recortado);
        mostrados++;
    }
    if (mostrados == 0) {
        consola_texto_color(c, 4, 14, "Sin libros disponibles.", COLOR_AVISO);
    }

    fila = 14;
    mostrados = 0;
    for (size_t i = 0; i < app_estudiantes_total(ui->app) && mostrados < limite; i++) {
        const Estudiante *e = app_estudiante_indice(ui->app, i);
        if (e->eliminado) continue;
        char linea[300];
        snprintf(linea, sizeof(linea), "E#%d %s", e->id, e->nombre);
        char recortado[200];
        ui_recortar(linea, recortado, sizeof(recortado),
                    (size_t)(c->ancho - columna_estudiantes - 2));
        consola_texto(c, columna_estudiantes, fila++, recortado);
        mostrados++;
    }
    if (mostrados == 0) {
        consola_texto_color(c, columna_estudiantes, 14, "Sin estudiantes activos.", COLOR_AVISO);
    }
}

static void formulario_prestamo(Interfaz *ui) {
    Fecha hoy = fecha_hoy();
    int dias = app_configuracion(ui->app)->dias_prestamo;
    if (dias < 1) dias = 7;
    int libro_id = 0;
    int estudiante_id = 0;
    int empleado_id = app_empleado_actual(ui->app);
    Fecha fecha_prestamo = hoy;
    Fecha fecha_limite = fecha_sumar_dias(hoy, dias);

    for (;;) {
        ui_encabezado(ui, "Inicio > Prestamos > Nuevo", "Registrar prestamo");
        dibujar_referencias_prestamo(ui);
        int fila = 7;
        if (!leer_identificador(ui, &fila, "ID del libro *", &libro_id)) return;
        if (!leer_identificador(ui, &fila, "ID del estudiante *", &estudiante_id)) return;
        if (!leer_identificador(ui, &fila, "ID del empleado responsable *", &empleado_id)) return;

        char defecto_prestamo[16];
        fecha_formatear(fecha_prestamo, defecto_prestamo, sizeof(defecto_prestamo));
        if (!ui_leer_fecha(ui, &fila, "Fecha de prestamo (AAAA-MM-DD) *", &fecha_prestamo,
                           defecto_prestamo, false, NULL)) return;
        char defecto_limite[16];
        fecha_formatear(fecha_limite, defecto_limite, sizeof(defecto_limite));
        if (!ui_leer_fecha(ui, &fila, "Fecha limite (AAAA-MM-DD) *", &fecha_limite,
                           defecto_limite, false, NULL)) return;

        ui_pie(ui, "Enter: registrar  Esc: cancelar");
        Error error;
        error_limpiar(&error);
        if (app_prestamo_crear(ui->app, libro_id, estudiante_id, empleado_id,
                               fecha_prestamo, fecha_limite, &error)) {
            ui_exito(ui, "Prestamo registrado correctamente.");
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
    }
}

static void flujo_devolucion(Interfaz *ui, int prestamo_id) {
    const Prestamo *prestamo = app_prestamo_por_id(ui->app, prestamo_id);
    if (prestamo == NULL) {
        ui_encabezado(ui, "Inicio > Devoluciones", "Registrar devolucion");
        ui_mensaje(ui, "El prestamo indicado no existe.", COLOR_ERROR);
        ui_esperar(ui);
        return;
    }
    if (prestamo->estado != PRESTAMO_ACTIVO) {
        ui_encabezado(ui, "Inicio > Devoluciones", "Registrar devolucion");
        ui_mensaje(ui, "El prestamo ya fue devuelto.", COLOR_AVISO);
        ui_esperar(ui);
        return;
    }

    Fecha fecha = fecha_hoy();
    int empleado_id = app_empleado_actual(ui->app);

    for (;;) {
        ui_encabezado(ui, "Inicio > Devoluciones > Confirmar", "Registrar devolucion");
        int fila = 7;
        consola_texto_color(&ui->consola, 3, fila++, "Datos del prestamo", COLOR_TITULO);
        consola_separador(&ui->consola, 3, fila++, 70);
        char linea[260];
        snprintf(linea, sizeof(linea), "Prestamo:   #%d", prestamo->id);
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Libro:      %s", texto_libro(ui->app, prestamo->libro_id));
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Estudiante: %s",
                 texto_estudiante(ui->app, prestamo->estudiante_id));
        consola_texto(&ui->consola, 4, fila++, linea);
        char texto_fecha[16];
        fecha_formatear(prestamo->fecha_limite, texto_fecha, sizeof(texto_fecha));
        snprintf(linea, sizeof(linea), "Fecha limite: %s", texto_fecha);
        consola_texto_color(&ui->consola, 4, fila++, linea,
                            app_prestamo_vencido(prestamo, fecha_hoy()) ? COLOR_ERROR
                                                                        : COLOR_NORMAL);
        int dias = app_dias_retraso(prestamo, fecha_hoy());
        snprintf(linea, sizeof(linea), "Retraso:    %d dia(s)", dias);
        consola_texto_color(&ui->consola, 4, fila++, linea,
                            dias > 0 ? COLOR_AVISO : COLOR_NORMAL);
        fila++;

        char defecto[16];
        fecha_formatear(fecha, defecto, sizeof(defecto));
        if (!ui_leer_fecha(ui, &fila, "Fecha real de devolucion (AAAA-MM-DD) *", &fecha,
                           defecto, false, NULL)) return;
        if (!leer_identificador(ui, &fila, "ID del empleado que recibe *", &empleado_id)) return;

        ui_pie(ui, "Enter: confirmar  Esc: cancelar");
        Error error;
        error_limpiar(&error);
        if (app_prestamo_devolver(ui->app, prestamo_id, empleado_id, fecha, &error)) {
            ui_exito(ui, app_ultimo_mensaje(ui->app));
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
        prestamo = app_prestamo_por_id(ui->app, prestamo_id);
        if (prestamo == NULL || prestamo->estado != PRESTAMO_ACTIVO) {
            return;
        }
    }
}

static void detalle_prestamo(Interfaz *ui, int prestamo_id) {
    const Prestamo *p = app_prestamo_por_id(ui->app, prestamo_id);
    ui_encabezado(ui, "Inicio > Prestamos > Detalle", "Detalle del prestamo");
    if (p == NULL) {
        ui_mensaje(ui, "El prestamo no existe.", COLOR_ERROR);
        ui_esperar(ui);
        return;
    }
    int fila = 7;
    char linea[320];
    snprintf(linea, sizeof(linea), "Prestamo: #%d", p->id);
    consola_texto_color(&ui->consola, 3, fila++, linea, COLOR_TITULO);
    snprintf(linea, sizeof(linea), "Libro: %s", texto_libro(ui->app, p->libro_id));
    consola_texto(&ui->consola, 3, fila++, linea);
    snprintf(linea, sizeof(linea), "Estudiante: %s", texto_estudiante(ui->app, p->estudiante_id));
    consola_texto(&ui->consola, 3, fila++, linea);
    snprintf(linea, sizeof(linea), "Responsable del prestamo: %s",
             texto_empleado(ui->app, p->empleado_prestamo_id));
    consola_texto(&ui->consola, 3, fila++, linea);
    char texto_fecha[16];
    fecha_formatear(p->fecha_prestamo, texto_fecha, sizeof(texto_fecha));
    snprintf(linea, sizeof(linea), "Fecha de prestamo: %s", texto_fecha);
    consola_texto(&ui->consola, 3, fila++, linea);
    fecha_formatear(p->fecha_limite, texto_fecha, sizeof(texto_fecha));
    snprintf(linea, sizeof(linea), "Fecha limite: %s", texto_fecha);
    consola_texto_color(&ui->consola, 3, fila++, linea,
                        app_prestamo_vencido(p, fecha_hoy()) ? COLOR_ERROR : COLOR_NORMAL);
    snprintf(linea, sizeof(linea), "Estado: %s",
             p->estado == PRESTAMO_ACTIVO ? "ACTIVO" : "DEVUELTO");
    consola_texto(&ui->consola, 3, fila++, linea);
    if (p->estado == PRESTAMO_DEVUELTO) {
        fecha_formatear(p->fecha_devolucion, texto_fecha, sizeof(texto_fecha));
        snprintf(linea, sizeof(linea), "Fecha de devolucion: %s", texto_fecha);
        consola_texto(&ui->consola, 3, fila++, linea);
        snprintf(linea, sizeof(linea), "Responsable de la devolucion: %s",
                 texto_empleado(ui->app, p->empleado_devolucion_id));
        consola_texto(&ui->consola, 3, fila++, linea);
        snprintf(linea, sizeof(linea), "Tardanza: %s", p->es_tardia ? "SI" : "NO");
        consola_texto_color(&ui->consola, 3, fila++, linea,
                            p->es_tardia ? COLOR_AVISO : COLOR_NORMAL);
    }
    if (p->estado == PRESTAMO_ACTIVO) {
        int dias = app_dias_retraso(p, fecha_hoy());
        snprintf(linea, sizeof(linea), "Dias de retraso: %d", dias);
        consola_texto_color(&ui->consola, 3, fila++, linea,
                            dias > 0 ? COLOR_AVISO : COLOR_NORMAL);
    }
    ui_pie(ui, "Esc/Enter: volver");
    for (;;) {
        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC || tecla == TECLA_ENTER || tecla == 'q') return;
    }
}

void pantalla_prestamos(Interfaz *ui) {
    char filtro[121] = "";
    int modo = 0; /* 0 activos, 1 vencidos, 2 todos */
    size_t seleccion = 0;
    Fecha hoy = fecha_hoy();

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_prestamos_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Prestamos", "Gestion de prestamos");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = 0;
        for (size_t i = 0; i < capacidad; i++) {
            const Prestamo *p = app_prestamo_indice(ui->app, i);
            if (modo == 0 && p->estado != PRESTAMO_ACTIVO) continue;
            if (modo == 1 && !app_prestamo_vencido(p, hoy)) continue;
            if (filtro[0] != '\0' &&
                !texto_contiene_ci(texto_libro(ui->app, p->libro_id), filtro) &&
                !texto_contiene_ci(texto_estudiante(ui->app, p->estudiante_id), filtro)) {
                continue;
            }
            indices[total++] = (int)i;
        }
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;
        const char *nombre_modo = modo == 0 ? "ACTIVOS" : (modo == 1 ? "VENCIDOS" : "TODOS");

        ui_encabezado(ui, "Inicio > Prestamos", "Gestion de prestamos");
        char extra[64];
        snprintf(extra, sizeof(extra), "  [%s]", nombre_modo);
        dibujar_resumen(ui, filtro, total, pagina, paginas, extra);
        dibujar_cabecera_tabla(ui, "ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      ESTADO");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay prestamos para el filtro actual. Pulse N para registrar uno.",
                                COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const Prestamo *p = app_prestamo_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                fila_prestamo(linea, sizeof(linea), ui->app, p, modo == 1);
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  N: nuevo  D: devolver  Enter: detalle  M: modo  /: buscar  C: limpiar  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == 'n') {
            mem_liberar(indices);
            formulario_prestamo(ui);
            continue;
        }
        if (tecla == 'm') {
            modo = (modo + 1) % 3;
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro), "Buscar por titulo del libro o nombre del estudiante");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'd' && total > 0) {
            const Prestamo *p = app_prestamo_indice(ui->app, indices[seleccion]);
            int id = p->id;
            bool activo = p->estado == PRESTAMO_ACTIVO;
            mem_liberar(indices);
            if (activo) {
                flujo_devolucion(ui, id);
            } else {
                ui_encabezado(ui, "Inicio > Prestamos", "Gestion de prestamos");
                ui_mensaje(ui, "El prestamo seleccionado ya fue devuelto.", COLOR_AVISO);
                ui_esperar(ui);
            }
            continue;
        }
        if (tecla == TECLA_ENTER && total > 0) {
            int id = app_prestamo_indice(ui->app, indices[seleccion])->id;
            mem_liberar(indices);
            detalle_prestamo(ui, id);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

void pantalla_devoluciones(Interfaz *ui) {
    char filtro[121] = "";
    size_t seleccion = 0;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_prestamos_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Devoluciones", "Registrar devoluciones");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = 0;
        for (size_t i = 0; i < capacidad; i++) {
            const Prestamo *p = app_prestamo_indice(ui->app, i);
            if (p->estado != PRESTAMO_ACTIVO) continue;
            if (filtro[0] != '\0' &&
                !texto_contiene_ci(texto_libro(ui->app, p->libro_id), filtro) &&
                !texto_contiene_ci(texto_estudiante(ui->app, p->estudiante_id), filtro)) {
                continue;
            }
            indices[total++] = (int)i;
        }
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, "Inicio > Devoluciones", "Registrar devoluciones");
        dibujar_resumen(ui, filtro, total, pagina, paginas, "  [prestamos activos]");
        dibujar_cabecera_tabla(ui, "ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      RETRASO");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay prestamos activos pendientes de devolucion.", COLOR_DESTACADO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const Prestamo *p = app_prestamo_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                fila_prestamo(linea, sizeof(linea), ui->app, p, true);
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  Enter/D: devolver  /: buscar  C: limpiar  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro), "Buscar por titulo del libro o nombre del estudiante");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if ((tecla == TECLA_ENTER || tecla == 'd') && total > 0) {
            const Prestamo *p = app_prestamo_indice(ui->app, indices[seleccion]);
            int id = p->id;
            mem_liberar(indices);
            flujo_devolucion(ui, id);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

/* ------------------------------------------------------------------ */
/* Historial                                                           */
/* ------------------------------------------------------------------ */

static bool evento_coincide(const EventoHistorial *evento, const char *filtro) {
    if (filtro == NULL || filtro[0] == '\0') return true;
    return texto_contiene_ci(evento->descripcion, filtro) ||
           texto_contiene_ci(historial_tipo_texto(evento->tipo), filtro) ||
           texto_contiene_ci(historial_entidad_texto(evento->entidad), filtro);
}

void pantalla_historial(Interfaz *ui) {
    char filtro[121] = "";
    size_t seleccion = 0;
    bool mas_reciente_primero = true;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        size_t capacidad = app_historial_total(ui->app);
        Error error;
        error_limpiar(&error);
        int *indices = capacidad > 0
                           ? (int *)mem_reservar(capacidad * sizeof(int), &error)
                           : NULL;
        if (capacidad > 0 && indices == NULL) {
            ui_encabezado(ui, "Inicio > Historial", "Historial de movimientos");
            ui_error(ui, &error);
            ui_esperar(ui);
            return;
        }
        size_t total = 0;
        if (mas_reciente_primero) {
            for (size_t i = capacidad; i > 0; i--) {
                const EventoHistorial *e = app_historial_indice(ui->app, i - 1);
                if (evento_coincide(e, filtro)) indices[total++] = (int)(i - 1);
            }
        } else {
            for (size_t i = 0; i < capacidad; i++) {
                const EventoHistorial *e = app_historial_indice(ui->app, i);
                if (evento_coincide(e, filtro)) indices[total++] = (int)i;
            }
        }
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, "Inicio > Historial", "Historial de movimientos");
        dibujar_resumen(ui, filtro, total, pagina, paginas,
                        mas_reciente_primero ? "  [recientes primero]" : "  [antiguos primero]");
        dibujar_cabecera_tabla(ui, "ID    FECHA/HORA         TIPO           ENTIDAD       DESCRIPCION");
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                "No hay movimientos que coincidan con el filtro.", COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                const EventoHistorial *e = app_historial_indice(ui->app, indices[inicio + (size_t)i]);
                char linea[900];
                linea[0] = '\0';
                char numero[16];
                snprintf(numero, sizeof(numero), "%d", e->id);
                campo(linea, sizeof(linea), numero, 6);
                char marca[24];
                snprintf(marca, sizeof(marca), "%04d-%02d-%02d %02d:%02d",
                         e->timestamp.fecha.anio, e->timestamp.fecha.mes, e->timestamp.fecha.dia,
                         e->timestamp.hora, e->timestamp.minuto);
                campo(linea, sizeof(linea), marca, 18);
                campo(linea, sizeof(linea), historial_tipo_texto(e->tipo), 15);
                campo(linea, sizeof(linea), historial_entidad_texto(e->entidad), 14);
                campo(linea, sizeof(linea), e->descripcion, 46);
                dibujar_fila(ui, fila_datos_inicio() + i, linea,
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  O: orden  /: buscar  C: limpiar  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) {
            mem_liberar(indices);
            return;
        }
        if (tecla == 'o') {
            mas_reciente_primero = !mas_reciente_primero;
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == '/') {
            pedir_filtro(ui, filtro, sizeof(filtro), "Buscar en el historial por texto, tipo o entidad");
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        if (tecla == 'c') {
            filtro[0] = '\0';
            seleccion = 0;
            mem_liberar(indices);
            continue;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
        mem_liberar(indices);
    }
}

/* ------------------------------------------------------------------ */
/* Reportes                                                            */
/* ------------------------------------------------------------------ */

#define ANCHO_FILA_REPORTE 512
typedef char FilaReporte[ANCHO_FILA_REPORTE];

static void mostrar_reporte(Interfaz *ui, const char *ruta, const char *titulo,
                            const char *cabecera, FilaReporte *filas, size_t total,
                            const char *nota, const char *mensaje_vacio) {
    size_t seleccion = 0;
    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        if (total == 0) {
            seleccion = 0;
        } else if (seleccion >= total) {
            seleccion = total - 1;
        }
        int por_pagina = filas_por_pagina(ui);
        size_t paginas = total == 0 ? 1 : (total + (size_t)por_pagina - 1) / (size_t)por_pagina;
        size_t pagina = total == 0 ? 0 : seleccion / (size_t)por_pagina;

        ui_encabezado(ui, ruta, titulo);
        char resumen[400];
        char resumen_visible[400];
        snprintf(resumen, sizeof(resumen), "Registros: %zu  |  Pagina %zu/%zu%s",
                 total, pagina + 1, paginas, nota == NULL ? "" : nota);
        ui_recortar(resumen, resumen_visible, sizeof(resumen_visible),
                    (size_t)(ui->consola.ancho - 3));
        consola_texto_color(&ui->consola, 2, 5, resumen_visible, COLOR_TENUE);
        dibujar_cabecera_tabla(ui, cabecera);
        if (total == 0) {
            consola_texto_color(&ui->consola, 3, 9,
                                mensaje_vacio == NULL ? "Sin resultados." : mensaje_vacio,
                                COLOR_AVISO);
        } else {
            size_t inicio = pagina * (size_t)por_pagina;
            for (int i = 0; i < por_pagina && inicio + (size_t)i < total; i++) {
                dibujar_fila(ui, fila_datos_inicio() + i, filas[inicio + (size_t)i],
                             inicio + (size_t)i == seleccion);
            }
        }
        ui_pie(ui, "Flechas: mover  RePag/AvPag: paginar  Esc/Enter: volver");
        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC || tecla == TECLA_ENTER || tecla == 'q') {
            return;
        }
        navegar_lista(tecla, &seleccion, total, por_pagina);
    }
}

static void reporte_inventario(Interfaz *ui) {
    size_t capacidad = app_libros_total(ui->app);
    Error error;
    error_limpiar(&error);
    FilaReporte *filas = capacidad > 0
                             ? (FilaReporte *)mem_reservar(capacidad * sizeof(FilaReporte), &error)
                             : NULL;
    if (capacidad > 0 && filas == NULL) {
        ui_encabezado(ui, "Inicio > Reportes", "Inventario y disponibilidad");
        ui_error(ui, &error);
        ui_esperar(ui);
        return;
    }
    size_t total = 0;
    for (size_t i = 0; i < capacidad; i++) {
        const Libro *l = app_libro_indice(ui->app, i);
        if (l->eliminado) continue;
        char *linea = filas[total];
        linea[0] = '\0';
        char numero[16];
        snprintf(numero, sizeof(numero), "%d", l->id);
        campo(linea, ANCHO_FILA_REPORTE, numero, 5);
        campo(linea, ANCHO_FILA_REPORTE, l->isbn, 15);
        campo(linea, ANCHO_FILA_REPORTE, l->titulo, 34);
        campo(linea, ANCHO_FILA_REPORTE, l->categoria, 16);
        snprintf(numero, sizeof(numero), "%d", l->cantidad_total);
        campo(linea, ANCHO_FILA_REPORTE, numero, 7);
        snprintf(numero, sizeof(numero), "%d", l->cantidad_disponible);
        campo(linea, ANCHO_FILA_REPORTE, numero, 7);
        total++;
    }
    mostrar_reporte(ui, "Inicio > Reportes > Inventario", "Inventario y disponibilidad",
                    "ID   ISBN            TITULO                             CATEGORIA        TOTAL  DISP.",
                    filas, total, "  [libros activos]",
                    "No hay libros activos para reportar.");
    mem_liberar(filas);
}

typedef struct CategoriaResumen {
    char nombre[61];
    int libros;
    int total;
    int disponible;
} CategoriaResumen;

static int comparar_categorias(const void *a, const void *b) {
    const CategoriaResumen *ca = (const CategoriaResumen *)a;
    const CategoriaResumen *cb = (const CategoriaResumen *)b;
    return strcmp(ca->nombre, cb->nombre);
}

static void reporte_categorias(Interfaz *ui) {
    size_t capacidad = app_libros_total(ui->app);
    Error error;
    error_limpiar(&error);
    CategoriaResumen *categorias = capacidad > 0
                                       ? (CategoriaResumen *)mem_reservar(
                                             capacidad * sizeof(CategoriaResumen), &error)
                                       : NULL;
    FilaReporte *filas = capacidad > 0
                             ? (FilaReporte *)mem_reservar(capacidad * sizeof(FilaReporte), &error)
                             : NULL;
    if (capacidad > 0 && (categorias == NULL || filas == NULL)) {
        mem_liberar(categorias);
        mem_liberar(filas);
        ui_encabezado(ui, "Inicio > Reportes", "Disponibilidad por categoria");
        ui_error(ui, &error);
        ui_esperar(ui);
        return;
    }
    size_t ncategorias = 0;
    for (size_t i = 0; i < capacidad; i++) {
        const Libro *l = app_libro_indice(ui->app, i);
        if (l->eliminado) continue;
        size_t j = 0;
        for (; j < ncategorias; j++) {
            if (strcmp(categorias[j].nombre, l->categoria) == 0) break;
        }
        if (j == ncategorias) {
            snprintf(categorias[ncategorias].nombre, sizeof(categorias[ncategorias].nombre), "%s",
                     l->categoria);
            categorias[ncategorias].libros = 0;
            categorias[ncategorias].total = 0;
            categorias[ncategorias].disponible = 0;
            ncategorias++;
        }
        categorias[j].libros++;
        categorias[j].total += l->cantidad_total;
        categorias[j].disponible += l->cantidad_disponible;
    }
    qsort(categorias, ncategorias, sizeof(CategoriaResumen), comparar_categorias);
    for (size_t i = 0; i < ncategorias; i++) {
        char *linea = filas[i];
        linea[0] = '\0';
        campo(linea, ANCHO_FILA_REPORTE, categorias[i].nombre, 34);
        char numero[16];
        snprintf(numero, sizeof(numero), "%d", categorias[i].libros);
        campo(linea, ANCHO_FILA_REPORTE, numero, 10);
        snprintf(numero, sizeof(numero), "%d", categorias[i].total);
        campo(linea, ANCHO_FILA_REPORTE, numero, 12);
        snprintf(numero, sizeof(numero), "%d", categorias[i].disponible);
        campo(linea, ANCHO_FILA_REPORTE, numero, 12);
    }
    mostrar_reporte(ui, "Inicio > Reportes > Categorias", "Disponibilidad por categoria",
                    "CATEGORIA                          LIBROS     EJEMPLARES  DISPONIBLES",
                    filas, ncategorias, "  [libros activos]",
                    "No hay libros activos para agrupar por categoria.");
    mem_liberar(categorias);
    mem_liberar(filas);
}

static void reporte_prestamos(Interfaz *ui, bool solo_vencidos) {
    size_t capacidad = app_prestamos_total(ui->app);
    Error error;
    error_limpiar(&error);
    FilaReporte *filas = capacidad > 0
                             ? (FilaReporte *)mem_reservar(capacidad * sizeof(FilaReporte), &error)
                             : NULL;
    if (capacidad > 0 && filas == NULL) {
        ui_encabezado(ui, "Inicio > Reportes", "Prestamos");
        ui_error(ui, &error);
        ui_esperar(ui);
        return;
    }
    Fecha hoy = fecha_hoy();
    size_t total = 0;
    for (size_t i = 0; i < capacidad; i++) {
        const Prestamo *p = app_prestamo_indice(ui->app, i);
        if (p->estado != PRESTAMO_ACTIVO) continue;
        if (solo_vencidos && !app_prestamo_vencido(p, hoy)) continue;
        fila_prestamo(filas[total], ANCHO_FILA_REPORTE, ui->app, p, solo_vencidos);
        total++;
    }
    if (solo_vencidos) {
        mostrar_reporte(ui, "Inicio > Reportes > Vencidos", "Prestamos vencidos",
                        "ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      RETRASO",
                        filas, total, "  [prestamos activos vencidos]",
                        "No hay prestamos vencidos: no existen retrasos.");
    } else {
        mostrar_reporte(ui, "Inicio > Reportes > Activos", "Prestamos activos",
                        "ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      ESTADO",
                        filas, total, "  [prestamos activos]",
                        "No hay prestamos activos en este momento.");
    }
    mem_liberar(filas);
}

void pantalla_reporte_vencidos(Interfaz *ui) {
    reporte_prestamos(ui, true);
}

typedef struct RankingLibro {
    int libro_id;
    int cantidad;
    char titulo[201];
} RankingLibro;

static int comparar_ranking(const void *a, const void *b) {
    const RankingLibro *ra = (const RankingLibro *)a;
    const RankingLibro *rb = (const RankingLibro *)b;
    if (ra->cantidad != rb->cantidad) {
        return rb->cantidad - ra->cantidad;
    }
    return strcmp(ra->titulo, rb->titulo);
}

static void reporte_ranking(Interfaz *ui) {
    size_t capacidad = app_libros_total(ui->app);
    Error error;
    error_limpiar(&error);
    RankingLibro *ranking = capacidad > 0
                                ? (RankingLibro *)mem_reservar(capacidad * sizeof(RankingLibro),
                                                               &error)
                                : NULL;
    FilaReporte *filas = capacidad > 0
                             ? (FilaReporte *)mem_reservar(capacidad * sizeof(FilaReporte), &error)
                             : NULL;
    if (capacidad > 0 && (ranking == NULL || filas == NULL)) {
        mem_liberar(ranking);
        mem_liberar(filas);
        ui_encabezado(ui, "Inicio > Reportes", "Libros mas prestados");
        ui_error(ui, &error);
        ui_esperar(ui);
        return;
    }
    size_t total = 0;
    for (size_t i = 0; i < capacidad; i++) {
        const Libro *l = app_libro_indice(ui->app, i);
        ranking[total].libro_id = l->id;
        ranking[total].cantidad = 0;
        snprintf(ranking[total].titulo, sizeof(ranking[total].titulo), "%s", l->titulo);
        total++;
    }
    for (size_t i = 0; i < app_prestamos_total(ui->app); i++) {
        const Prestamo *p = app_prestamo_indice(ui->app, i);
        for (size_t j = 0; j < total; j++) {
            if (ranking[j].libro_id == p->libro_id) {
                ranking[j].cantidad++;
                break;
            }
        }
    }
    qsort(ranking, total, sizeof(RankingLibro), comparar_ranking);
    for (size_t i = 0; i < total; i++) {
        char *linea = filas[i];
        linea[0] = '\0';
        char numero[24];
        snprintf(numero, sizeof(numero), "%zu", i + 1);
        campo(linea, ANCHO_FILA_REPORTE, numero, 6);
        snprintf(numero, sizeof(numero), "%d", ranking[i].libro_id);
        campo(linea, ANCHO_FILA_REPORTE, numero, 7);
        campo(linea, ANCHO_FILA_REPORTE, ranking[i].titulo, 40);
        snprintf(numero, sizeof(numero), "%d", ranking[i].cantidad);
        campo(linea, ANCHO_FILA_REPORTE, numero, 10);
    }
    mostrar_reporte(ui, "Inicio > Reportes > Mas prestados", "Libros mas prestados",
                    "PUESTO ID      TITULO                                   PRESTAMOS",
                    filas, total, "  [prestamos historicos por libro]",
                    "No hay libros registrados para calcular el ranking.");
    mem_liberar(ranking);
    mem_liberar(filas);
}

static void reporte_historial_rango(Interfaz *ui) {
    Fecha hoy = fecha_hoy();
    Fecha inicio = fecha_sumar_dias(hoy, -30);
    Fecha fin = hoy;

    for (;;) {
        ui_encabezado(ui, "Inicio > Reportes > Historial", "Historial por rango de fechas");
        int fila = 7;
        consola_texto(&ui->consola, 3, fila++,
                      "Indique el rango de fechas del reporte (AAAA-MM-DD).");
        fila++;
        char defecto_inicio[16];
        char defecto_fin[16];
        fecha_formatear(inicio, defecto_inicio, sizeof(defecto_inicio));
        fecha_formatear(fin, defecto_fin, sizeof(defecto_fin));
        if (!ui_leer_fecha(ui, &fila, "Fecha inicial *", &inicio, defecto_inicio, false, NULL)) {
            return;
        }
        if (!ui_leer_fecha(ui, &fila, "Fecha final *", &fin, defecto_fin, false, NULL)) {
            return;
        }
        if (fecha_comparar(inicio, fin) > 0) {
            ui_error(ui, NULL);
            ui_mensaje(ui, "La fecha inicial no puede ser posterior a la final.", COLOR_ERROR);
            ui_esperar(ui);
            continue;
        }
        break;
    }

    size_t capacidad = app_historial_total(ui->app);
    Error error;
    error_limpiar(&error);
    FilaReporte *filas = capacidad > 0
                             ? (FilaReporte *)mem_reservar(capacidad * sizeof(FilaReporte), &error)
                             : NULL;
    if (capacidad > 0 && filas == NULL) {
        ui_encabezado(ui, "Inicio > Reportes > Historial", "Historial por rango de fechas");
        ui_error(ui, &error);
        ui_esperar(ui);
        return;
    }
    size_t total = 0;
    int altas = 0, modificaciones = 0, bajas = 0, prestamos = 0, devoluciones = 0;
    for (size_t i = 0; i < capacidad; i++) {
        const EventoHistorial *e = app_historial_indice(ui->app, i);
        if (fecha_comparar(e->timestamp.fecha, inicio) < 0) continue;
        if (fecha_comparar(e->timestamp.fecha, fin) > 0) continue;
        char *linea = filas[total];
        linea[0] = '\0';
        char numero[16];
        snprintf(numero, sizeof(numero), "%d", e->id);
        campo(linea, ANCHO_FILA_REPORTE, numero, 6);
        char marca[24];
        snprintf(marca, sizeof(marca), "%04d-%02d-%02d %02d:%02d",
                 e->timestamp.fecha.anio, e->timestamp.fecha.mes, e->timestamp.fecha.dia,
                 e->timestamp.hora, e->timestamp.minuto);
        campo(linea, ANCHO_FILA_REPORTE, marca, 18);
        campo(linea, ANCHO_FILA_REPORTE, historial_tipo_texto(e->tipo), 15);
        campo(linea, ANCHO_FILA_REPORTE, historial_entidad_texto(e->entidad), 14);
        campo(linea, ANCHO_FILA_REPORTE, e->descripcion, 46);
        total++;
        switch (e->tipo) {
            case EVENTO_ALTA: altas++; break;
            case EVENTO_MODIFICACION: modificaciones++; break;
            case EVENTO_BAJA: bajas++; break;
            case EVENTO_PRESTAMO: prestamos++; break;
            case EVENTO_DEVOLUCION: devoluciones++; break;
        }
    }
    char nota[320];
    char desde[16];
    char hasta[16];
    fecha_formatear(inicio, desde, sizeof(desde));
    fecha_formatear(fin, hasta, sizeof(hasta));
    snprintf(nota, sizeof(nota),
             "  [%s a %s | Altas %d, Modificaciones %d, Bajas %d, Prestamos %d, Devoluciones %d]",
             desde, hasta, altas, modificaciones, bajas, prestamos, devoluciones);
    mostrar_reporte(ui, "Inicio > Reportes > Historial", "Historial por rango de fechas",
                    "ID    FECHA/HORA         TIPO           ENTIDAD       DESCRIPCION",
                    filas, total, nota, "No hay movimientos en el rango indicado.");
    mem_liberar(filas);
}

void pantalla_reportes(Interfaz *ui) {
    static const char *opciones[] = {
        "Inventario y disponibilidad",
        "Disponibilidad por categoria",
        "Prestamos activos",
        "Prestamos vencidos",
        "Historial por rango de fechas",
        "Libros mas prestados",
        "Volver al menu principal"
    };
    const int total_opciones = (int)(sizeof(opciones) / sizeof(opciones[0]));
    int seleccion = 0;

    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        ui_encabezado(ui, "Inicio > Reportes", "Reportes");
        consola_texto_color(&ui->consola, 3, 7, "Seleccione un reporte:", COLOR_TITULO);
        int fila = 9;
        for (int i = 0; i < total_opciones; i++) {
            char linea[200];
            snprintf(linea, sizeof(linea), "%s%s", i == seleccion ? "> " : "  ", opciones[i]);
            consola_texto_color(&ui->consola, 4, fila++, linea,
                                i == seleccion ? COLOR_DESTACADO : COLOR_NORMAL);
        }
        int x = 55;
        if (x < ui->consola.ancho - 30) {
            char linea[120];
            consola_texto_color(&ui->consola, x, 9, "Datos disponibles", COLOR_TITULO);
            snprintf(linea, sizeof(linea), "Libros activos: %zu", app_libros_operativos(ui->app));
            consola_texto(&ui->consola, x, 10, linea);
            snprintf(linea, sizeof(linea), "Estudiantes activos: %zu",
                     app_estudiantes_operativos(ui->app));
            consola_texto(&ui->consola, x, 11, linea);
            snprintf(linea, sizeof(linea), "Prestamos activos: %zu", app_prestamos_activos(ui->app));
            consola_texto(&ui->consola, x, 12, linea);
            snprintf(linea, sizeof(linea), "Eventos de historial: %zu", app_historial_total(ui->app));
            consola_texto(&ui->consola, x, 13, linea);
        }
        ui_pie(ui, "Flechas: mover  Enter: abrir  1-6: acceso directo  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) return;
        if (tecla >= '1' && tecla <= '6') {
            seleccion = tecla - '1';
        }
        if (tecla == TECLA_ARRIBA && seleccion > 0) {
            seleccion--;
            continue;
        }
        if (tecla == TECLA_ABAJO && seleccion + 1 < total_opciones) {
            seleccion++;
            continue;
        }
        if (tecla == TECLA_INICIO) {
            seleccion = 0;
            continue;
        }
        if (tecla == TECLA_FIN) {
            seleccion = total_opciones - 1;
            continue;
        }
        if (tecla == TECLA_ENTER || (tecla >= '1' && tecla <= '6')) {
            switch (seleccion) {
                case 0: reporte_inventario(ui); break;
                case 1: reporte_categorias(ui); break;
                case 2: reporte_prestamos(ui, false); break;
                case 3: reporte_prestamos(ui, true); break;
                case 4: reporte_historial_rango(ui); break;
                case 5: reporte_ranking(ui); break;
                default: return;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Configuracion                                                       */
/* ------------------------------------------------------------------ */

static void formulario_configuracion(Interfaz *ui) {
    Configuracion config = *app_configuracion(ui->app);
    for (;;) {
        ui_encabezado(ui, "Inicio > Configuracion > Editar", "Editar configuracion");
        int fila = 8;
        consola_texto(&ui->consola, 3, 7,
                      "Ajuste los parametros del sistema. Esc cancela la captura.");
        if (!ui_leer_entero(ui, &fila, "Dias de prestamo (1-365) *", &config.dias_prestamo,
                            config.dias_prestamo, 1, 365)) return;
        if (!ui_leer_entero(ui, &fila, "Maximo de prestamos por estudiante (1-50) *",
                            &config.max_prestamos_estudiante,
                            config.max_prestamos_estudiante, 1, 50)) return;
        if (!ui_leer_texto(ui, &fila, "Tema (claro/oscuro) *", config.tema,
                           sizeof(config.tema), mostrar_defecto(config.tema))) return;
        if (!ui_leer_texto(ui, &fila, "Modo de caracteres (auto/si/no) *", config.utf8,
                           sizeof(config.utf8), mostrar_defecto(config.utf8))) return;
        char respaldo[8];
        texto_copiar(respaldo, sizeof(respaldo), config.respaldo_automatico ? "si" : "no");
        if (!ui_leer_texto(ui, &fila, "Respaldo automatico (si/no) *", respaldo,
                           sizeof(respaldo), mostrar_defecto(respaldo))) return;
        config.respaldo_automatico = texto_comparar_ci(respaldo, "si");
        ui_pie(ui, "Enter: guardar  Esc: cancelar");

        Error error;
        error_limpiar(&error);
        if (app_configuracion_actualizar(ui->app, &config, &error)) {
            ui_exito(ui, "Configuracion guardada correctamente.");
            ui_esperar(ui);
            return;
        }
        ui_error(ui, &error);
        ui_esperar(ui);
    }
}

static void crear_respaldo_interactivo(Interfaz *ui) {
    char ruta[1024];
    Error error;
    error_limpiar(&error);
    if (app_respaldo_crear(ui->app, ruta, sizeof(ruta), &error)) {
        char mensaje[1200];
        snprintf(mensaje, sizeof(mensaje), "Respaldo creado en: %s", ruta);
        ui_exito(ui, mensaje);
    } else {
        ui_error(ui, &error);
    }
    ui_esperar(ui);
}

void pantalla_configuracion(Interfaz *ui) {
    for (;;) {
        consola_actualizar_tamano(&ui->consola);
        if (!ui_tamano_adecuado(ui)) {
            ui_pantalla_tamano(ui);
            continue;
        }
        const Configuracion *config = app_configuracion(ui->app);
        ui_encabezado(ui, "Inicio > Configuracion", "Configuracion del sistema");
        int fila = 7;
        char linea[600];
        consola_texto_color(&ui->consola, 3, fila++, "Parametros actuales", COLOR_TITULO);
        consola_separador(&ui->consola, 3, fila++, 70);
        snprintf(linea, sizeof(linea), "Dias de prestamo por defecto:        %d",
                 config->dias_prestamo);
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Maximo de prestamos por estudiante:  %d",
                 config->max_prestamos_estudiante);
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Tema:                                %s", config->tema);
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Modo de caracteres:                  %s", config->utf8);
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Respaldo automatico:                 %s",
                 config->respaldo_automatico ? "si" : "no");
        consola_texto(&ui->consola, 4, fila++, linea);
        fila++;
        consola_texto_color(&ui->consola, 3, fila++, "Almacenamiento", COLOR_TITULO);
        consola_separador(&ui->consola, 3, fila++, 70);
        snprintf(linea, sizeof(linea), "Ruta de datos: %s", app_directorio(ui->app));
        consola_texto(&ui->consola, 4, fila++, linea);
        snprintf(linea, sizeof(linea), "Estado del journal: %s",
                 app_journal_limpio(ui->app) ? "LIMPIO" : "PENDIENTE");
        consola_texto_color(&ui->consola, 4, fila++, linea,
                            app_journal_limpio(ui->app) ? COLOR_DESTACADO : COLOR_AVISO);
        if (app_solo_lectura(ui->app)) {
            consola_texto_color(&ui->consola, 4, fila++,
                                "Modo de solo lectura activo: no se aceptan cambios.", COLOR_ERROR);
        }
        if (app_advertencia(ui->app)[0] != '\0') {
            consola_texto_color(&ui->consola, 4, fila++,
                                app_advertencia(ui->app), COLOR_AVISO);
        }
        ui_pie(ui, "E: editar parametros  R: crear respaldo manual  Esc: volver");

        int tecla = consola_tecla(&ui->consola);
        if (tecla == TECLA_ESC) return;
        if (tecla == 'e') {
            formulario_configuracion(ui);
        } else if (tecla == 'r') {
            crear_respaldo_interactivo(ui);
        }
    }
}
