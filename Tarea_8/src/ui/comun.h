#ifndef BIBLIOTECA_UI_COMUN_H
#define BIBLIOTECA_UI_COMUN_H

#include <stdbool.h>
#include <stddef.h>

#include "app.h"
#include "ui/consola.h"
#include "util/error.h"
#include "util/fechas.h"

typedef struct Interfaz {
    Consola consola;
    App *app;
} Interfaz;

bool ui_iniciar(Interfaz *ui, App *app);
void ui_cerrar(Interfaz *ui);
bool ui_tamano_adecuado(const Interfaz *ui);
void ui_pantalla_tamano(Interfaz *ui);

void ui_encabezado(Interfaz *ui, const char *ruta, const char *titulo);
void ui_pie(Interfaz *ui, const char *atajos);
void ui_mensaje(Interfaz *ui, const char *texto, WORD color);
void ui_error(Interfaz *ui, const Error *error);
void ui_exito(Interfaz *ui, const char *texto);
void ui_aviso(Interfaz *ui, const char *texto);
void ui_esperar(Interfaz *ui);
bool ui_confirmar(Interfaz *ui, const char *pregunta);

bool ui_leer_texto(Interfaz *ui, int *fila, const char *etiqueta,
                   char *buffer, size_t tam, const char *defecto);
bool ui_leer_fecha(Interfaz *ui, int *fila, const char *etiqueta, Fecha *fecha,
                   const char *defecto, bool permitir_vacio, bool *vacio);
bool ui_leer_entero(Interfaz *ui, int *fila, const char *etiqueta, int *valor,
                    int defecto, int minimo, int maximo);

void ui_fecha_texto(Fecha fecha, char *buffer, size_t tam);
void ui_recortar(const char *origen, char *destino, size_t capacidad, size_t columnas);
size_t ui_ancho_visible(const char *texto);
void ui_centrar_texto(Interfaz *ui, int y, const char *texto, WORD color);

#endif
