#include "comun.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/texto.h"

static size_t utf8_largo(const char *texto) {
    size_t total = 0;
    const unsigned char *p = (const unsigned char *)texto;
    while (*p != '\0') {
        if ((*p & 0xC0) != 0x80) {
            total++;
        }
        p++;
    }
    return total;
}

static size_t utf8_paso(unsigned char caracter) {
    if ((caracter & 0xE0) == 0xC0) return 2;
    if ((caracter & 0xF0) == 0xE0) return 3;
    if ((caracter & 0xF8) == 0xF0) return 4;
    return 1;
}

bool ui_iniciar(Interfaz *ui, App *app) {
    if (ui == NULL || app == NULL) {
        return false;
    }
    memset(ui, 0, sizeof(*ui));
    ui->app = app;
    if (!consola_iniciar(&ui->consola)) {
        return false;
    }
    return true;
}

void ui_cerrar(Interfaz *ui) {
    if (ui != NULL) {
        consola_restaurar(&ui->consola);
    }
}

bool ui_tamano_adecuado(const Interfaz *ui) {
    return ui != NULL && ui->consola.ancho >= 80 && ui->consola.alto >= 24;
}

void ui_pantalla_tamano(Interfaz *ui) {
    if (ui == NULL) return;
    consola_limpiar(&ui->consola);
    consola_centrar(&ui->consola, ui->consola.alto / 2 - 3,
                    "La ventana es demasiado pequena", COLOR_ERROR);
    consola_centrar(&ui->consola, ui->consola.alto / 2 - 1,
                    "Amplie la consola a un minimo de 80x24", COLOR_AVISO);
    char actual[80];
    snprintf(actual, sizeof(actual), "Tamano actual: %dx%d", ui->consola.ancho, ui->consola.alto);
    consola_centrar(&ui->consola, ui->consola.alto / 2 + 1, actual, COLOR_TENUE);
    consola_centrar(&ui->consola, ui->consola.alto / 2 + 3,
                    "Presione una tecla para reintentar", COLOR_TENUE);
    (void)consola_tecla(&ui->consola);
}

static const char *empleado_actual_nombre(const Interfaz *ui) {
    const Empleado *empleado = app_empleado_por_id(ui->app, app_empleado_actual(ui->app));
    return empleado == NULL ? "Sin responsable" : empleado->nombre;
}

void ui_encabezado(Interfaz *ui, const char *ruta, const char *titulo) {
    if (ui == NULL) return;
    Consola *c = &ui->consola;
    consola_limpiar(c);
    consola_texto_color(c, 2, 0, "SISTEMA DE BIBLIOTECA", COLOR_TITULO);

    char responsable[160];
    snprintf(responsable, sizeof(responsable), "Responsable: %s", empleado_actual_nombre(ui));
    int x = c->ancho - (int)utf8_largo(responsable) - 2;
    if (x > 22) {
        consola_texto(c, x, 0, responsable);
    }

    char ruta_texto[300];
    snprintf(ruta_texto, sizeof(ruta_texto), "Ruta: %s", ruta == NULL ? "Inicio" : ruta);
    consola_texto_color(c, 2, 1, ruta_texto, COLOR_TENUE);

    FechaHora ahora;
    fecha_hora_ahora(&ahora);
    char marca[32];
    snprintf(marca, sizeof(marca), "%04d-%02d-%02d %02d:%02d",
             ahora.fecha.anio, ahora.fecha.mes, ahora.fecha.dia, ahora.hora, ahora.minuto);
    int xm = c->ancho - (int)strlen(marca) - 2;
    if (xm > 2) {
        consola_texto_color(c, xm, 1, marca, COLOR_TENUE);
    }
    consola_separador(c, 0, 2, c->ancho);
    if (titulo != NULL && titulo[0] != '\0') {
        consola_texto_color(c, 2, 3, titulo, COLOR_DESTACADO);
    }
    consola_separador(c, 0, 4, c->ancho);
}

void ui_pie(Interfaz *ui, const char *atajos) {
    if (ui == NULL) return;
    Consola *c = &ui->consola;
    consola_separador(c, 0, c->alto - 2, c->ancho);
    char recortado[512];
    ui_recortar(atajos == NULL ? "" : atajos, recortado, sizeof(recortado),
                (size_t)(c->ancho - 24));
    consola_texto_color(c, 1, c->alto - 1, recortado, COLOR_TENUE);

    const char *estado;
    WORD color;
    if (app_solo_lectura(ui->app)) {
        estado = "SOLO LECTURA";
        color = COLOR_ERROR;
    } else if (!app_journal_limpio(ui->app)) {
        estado = "JOURNAL PENDIENTE";
        color = COLOR_AVISO;
    } else {
        estado = "ALMACEN OK";
        color = COLOR_DESTACADO;
    }
    int x = c->ancho - (int)strlen(estado) - 2;
    if (x > 0) {
        consola_texto_color(c, x, c->alto - 1, estado, color);
    }
}

void ui_mensaje(Interfaz *ui, const char *texto, WORD color) {
    if (ui == NULL) return;
    Consola *c = &ui->consola;
    int fila = c->alto - 3;
    COORD posicion = {0, (SHORT)fila};
    DWORD escritos = 0;
    FillConsoleOutputCharacterA(c->salida, ' ', (DWORD)c->ancho, posicion, &escritos);
    FillConsoleOutputAttribute(c->salida, COLOR_NORMAL, (DWORD)c->ancho, posicion, &escritos);
    char recortado[512];
    ui_recortar(texto == NULL ? "" : texto, recortado, sizeof(recortado), (size_t)(c->ancho - 2));
    consola_texto_color(c, 1, fila, recortado, color);
}

void ui_error(Interfaz *ui, const Error *error) {
    if (error == NULL) return;
    char texto[400];
    if (error->campo[0] != '\0') {
        snprintf(texto, sizeof(texto), "Error: %s (%s)", error->mensaje, error->campo);
    } else {
        snprintf(texto, sizeof(texto), "Error: %s", error->mensaje);
    }
    ui_mensaje(ui, texto, COLOR_ERROR);
}

void ui_exito(Interfaz *ui, const char *texto) {
    ui_mensaje(ui, texto, COLOR_DESTACADO);
}

void ui_aviso(Interfaz *ui, const char *texto) {
    ui_mensaje(ui, texto, COLOR_AVISO);
}

void ui_esperar(Interfaz *ui) {
    if (ui == NULL) return;
    Consola *c = &ui->consola;
    consola_texto_color(c, 2, c->alto - 4, "Presione una tecla para continuar...", COLOR_TENUE);
    (void)consola_tecla(c);
}

bool ui_confirmar(Interfaz *ui, const char *pregunta) {
    if (ui == NULL) return false;
    return consola_confirmar(&ui->consola, pregunta);
}

bool ui_leer_texto(Interfaz *ui, int *fila, const char *etiqueta,
                   char *buffer, size_t tam, const char *defecto) {
    if (ui == NULL || fila == NULL) return false;
    bool ok = consola_linea_defecto(&ui->consola, 3, *fila, etiqueta, buffer, tam, defecto);
    if (ok) {
        (*fila)++;
    }
    return ok;
}

bool ui_leer_fecha(Interfaz *ui, int *fila, const char *etiqueta, Fecha *fecha,
                   const char *defecto, bool permitir_vacio, bool *vacio) {
    if (ui == NULL || fila == NULL || fecha == NULL) return false;
    for (;;) {
        char texto[64];
        if (!consola_linea_defecto(&ui->consola, 3, *fila, etiqueta, texto, sizeof(texto), defecto)) {
            return false;
        }
        if (texto[0] == '\0' && permitir_vacio) {
            if (vacio != NULL) *vacio = true;
            (*fila)++;
            return true;
        }
        Error error;
        error_limpiar(&error);
        if (fecha_parsear(texto, fecha, &error)) {
            if (vacio != NULL) *vacio = false;
            (*fila)++;
            return true;
        }
        ui_mensaje(ui, "Fecha invalida: use el formato AAAA-MM-DD", COLOR_ERROR);
    }
}

bool ui_leer_entero(Interfaz *ui, int *fila, const char *etiqueta, int *valor,
                    int defecto, int minimo, int maximo) {
    if (ui == NULL || fila == NULL || valor == NULL) return false;
    char defecto_texto[24];
    snprintf(defecto_texto, sizeof(defecto_texto), "%d", defecto);
    for (;;) {
        char texto[64];
        if (!consola_linea_defecto(&ui->consola, 3, *fila, etiqueta, texto, sizeof(texto),
                                   defecto_texto)) {
            return false;
        }
        char *fin = NULL;
        long numero = strtol(texto, &fin, 10);
        if (fin != NULL && *fin == '\0' && fin != texto && numero >= minimo && numero <= maximo) {
            *valor = (int)numero;
            (*fila)++;
            return true;
        }
        char mensaje[160];
        snprintf(mensaje, sizeof(mensaje), "Valor invalido: debe estar entre %d y %d",
                 minimo, maximo);
        ui_mensaje(ui, mensaje, COLOR_ERROR);
    }
}

void ui_fecha_texto(Fecha fecha, char *buffer, size_t tam) {
    fecha_formatear(fecha, buffer, tam);
}

size_t ui_ancho_visible(const char *texto) {
    return texto == NULL ? 0 : utf8_largo(texto);
}

void ui_recortar(const char *origen, char *destino, size_t capacidad, size_t columnas) {
    if (destino == NULL || capacidad == 0) return;
    if (origen == NULL) {
        destino[0] = '\0';
        return;
    }
    size_t total = utf8_largo(origen);
    if (total <= columnas) {
        texto_copiar(destino, capacidad, origen);
        return;
    }
    size_t limite = columnas > 3 ? columnas - 3 : 0;
    size_t visibles = 0;
    size_t i = 0;
    while (origen[i] != '\0' && visibles < limite) {
        size_t paso = utf8_paso((unsigned char)origen[i]);
        if (i + paso + 3 >= capacidad) break;
        i += paso;
        visibles++;
    }
    memcpy(destino, origen, i);
    memcpy(destino + i, "...", 4);
}

void ui_centrar_texto(Interfaz *ui, int y, const char *texto, WORD color) {
    if (ui == NULL) return;
    consola_centrar(&ui->consola, y, texto, color);
}
