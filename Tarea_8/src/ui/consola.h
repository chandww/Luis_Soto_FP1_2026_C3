#ifndef BIBLIOTECA_UI_CONSOLA_H
#define BIBLIOTECA_UI_CONSOLA_H

#include <stdbool.h>
#include <stddef.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

typedef struct Consola {
    HANDLE salida;
    HANDLE entrada;
    int ancho;
    int alto;
    bool utf8;
    bool vt;
    WORD color_actual;
} Consola;

enum {
    COLOR_NORMAL = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
    COLOR_TITULO = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    COLOR_DESTACADO = FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    COLOR_ERROR = FOREGROUND_RED | FOREGROUND_INTENSITY,
    COLOR_AVISO = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    COLOR_TENUE = FOREGROUND_INTENSITY
};

enum {
    TECLA_NINGUNA = -1,
    TECLA_ARRIBA = 1000,
    TECLA_ABAJO = 1001,
    TECLA_IZQUIERDA = 1002,
    TECLA_DERECHA = 1003,
    TECLA_INICIO = 1004,
    TECLA_FIN = 1005,
    TECLA_REPAG = 1006,
    TECLA_AVPAG = 1007,
    TECLA_ESC = 27,
    TECLA_ENTER = 13,
    TECLA_TAB = 9,
    TECLA_BACKSPACE = 8
};

bool consola_iniciar(Consola *consola);
void consola_restaurar(Consola *consola);
void consola_actualizar_tamano(Consola *consola);
void consola_limpiar(Consola *consola);
void consola_color(Consola *consola, WORD color);
void consola_texto(Consola *consola, int x, int y, const char *texto);
void consola_texto_color(Consola *consola, int x, int y, const char *texto, WORD color);
void consola_centrar(Consola *consola, int y, const char *texto, WORD color);
void consola_caja(Consola *consola, int x, int y, int ancho, int alto, const char *titulo);
void consola_separador(Consola *consola, int x, int y, int ancho);
void consola_estado(Consola *consola, const char *texto, WORD color);
int consola_tecla(Consola *consola);
bool consola_linea(Consola *consola, int x, int y, const char *etiqueta, char *buffer, size_t tam);
bool consola_linea_defecto(Consola *consola, int x, int y, const char *etiqueta,
                           char *buffer, size_t tam, const char *defecto);
void consola_pausa(Consola *consola);
void consola_mensaje(Consola *consola, const char *texto, WORD color);
bool consola_confirmar(Consola *consola, const char *pregunta);

#endif
