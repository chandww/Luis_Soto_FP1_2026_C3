#include "consola.h"

#include <ctype.h>
#include <conio.h>
#include <stdio.h>
#include <string.h>

#include "util/texto.h"

static int ancho_visible(const char *texto) {
    int ancho = 0;
    const unsigned char *p = (const unsigned char *)texto;
    while (*p != '\0') {
        if ((*p & 0xC0) != 0x80) {
            ancho++;
        }
        p++;
    }
    return ancho;
}

static void obtener_tamano(Consola *consola) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(consola->salida, &info)) {
        consola->ancho = info.srWindow.Right - info.srWindow.Left + 1;
        consola->alto = info.srWindow.Bottom - info.srWindow.Top + 1;
    } else {
        consola->ancho = 100;
        consola->alto = 30;
    }
    if (consola->ancho < 40) consola->ancho = 40;
    if (consola->alto < 12) consola->alto = 12;
}

bool consola_iniciar(Consola *consola) {
    if (consola == NULL) {
        return false;
    }
    memset(consola, 0, sizeof(*consola));
    consola->salida = GetStdHandle(STD_OUTPUT_HANDLE);
    consola->entrada = GetStdHandle(STD_INPUT_HANDLE);
    if (consola->salida == INVALID_HANDLE_VALUE || consola->entrada == INVALID_HANDLE_VALUE) {
        return false;
    }
    consola->utf8 = SetConsoleOutputCP(CP_UTF8) != 0;
    SetConsoleCP(CP_UTF8);
    DWORD modo = 0;
    if (GetConsoleMode(consola->salida, &modo)) {
        consola->vt = SetConsoleMode(consola->salida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    }
    CONSOLE_CURSOR_INFO cursor;
    if (GetConsoleCursorInfo(consola->salida, &cursor)) {
        cursor.bVisible = TRUE;
        SetConsoleCursorInfo(consola->salida, &cursor);
    }
    obtener_tamano(consola);
    consola_color(consola, COLOR_NORMAL);
    return true;
}

void consola_restaurar(Consola *consola) {
    if (consola == NULL) {
        return;
    }
    consola_color(consola, COLOR_NORMAL);
    consola_limpiar(consola);
}

void consola_actualizar_tamano(Consola *consola) {
    if (consola != NULL) {
        obtener_tamano(consola);
    }
}

void consola_limpiar(Consola *consola) {
    if (consola == NULL) {
        return;
    }
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD escritos = 0;
    COORD inicio = {0, 0};
    if (GetConsoleScreenBufferInfo(consola->salida, &info)) {
        DWORD celdas = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
        FillConsoleOutputCharacterA(consola->salida, ' ', celdas, inicio, &escritos);
        FillConsoleOutputAttribute(consola->salida, COLOR_NORMAL, celdas, inicio, &escritos);
        SetConsoleCursorPosition(consola->salida, inicio);
    }
}

void consola_color(Consola *consola, WORD color) {
    if (consola != NULL) {
        consola->color_actual = color;
        SetConsoleTextAttribute(consola->salida, color);
    }
}

void consola_texto(Consola *consola, int x, int y, const char *texto) {
    if (consola == NULL || texto == NULL) {
        return;
    }
    if (x < 0 || y < 0 || x >= consola->ancho || y >= consola->alto) {
        return;
    }
    COORD posicion = {(SHORT)x, (SHORT)y};
    SetConsoleCursorPosition(consola->salida, posicion);
    char buffer[512];
    texto_copiar(buffer, sizeof(buffer), texto);
    fputs(buffer, stdout);
    fflush(stdout);
}

void consola_texto_color(Consola *consola, int x, int y, const char *texto, WORD color) {
    consola_color(consola, color);
    consola_texto(consola, x, y, texto);
    consola_color(consola, COLOR_NORMAL);
}

void consola_centrar(Consola *consola, int y, const char *texto, WORD color) {
    if (consola == NULL || texto == NULL) {
        return;
    }
    int x = (consola->ancho - ancho_visible(texto)) / 2;
    if (x < 0) x = 0;
    consola_texto_color(consola, x, y, texto, color);
}

void consola_caja(Consola *consola, int x, int y, int ancho, int alto, const char *titulo) {
    if (consola == NULL || ancho < 4 || alto < 3) {
        return;
    }
    char linea[512];
    if (ancho >= (int)sizeof(linea)) ancho = (int)sizeof(linea) - 1;
    memset(linea, '-', (size_t)(ancho - 2));
    linea[ancho - 2] = '\0';
    char superior[520];
    snprintf(superior, sizeof(superior), "+%s+", linea);
    consola_texto(consola, x, y, superior);
    consola_texto(consola, x, y + alto - 1, superior);
    for (int i = 1; i < alto - 1; i++) {
        consola_texto(consola, x, y + i, "|");
        consola_texto(consola, x + ancho - 1, y + i, "|");
    }
    if (titulo != NULL && titulo[0] != '\0') {
        char rotulo[128];
        snprintf(rotulo, sizeof(rotulo), " %s ", titulo);
        consola_texto_color(consola, x + 2, y, rotulo, COLOR_TITULO);
    }
}

void consola_separador(Consola *consola, int x, int y, int ancho) {
    if (ancho < 1) return;
    char linea[512];
    if (ancho >= (int)sizeof(linea)) ancho = (int)sizeof(linea) - 1;
    memset(linea, '-', (size_t)ancho);
    linea[ancho] = '\0';
    consola_texto(consola, x, y, linea);
}

void consola_estado(Consola *consola, const char *texto, WORD color);

static void limpiar_linea(Consola *consola, int y) {
    if (consola == NULL || y < 0 || y >= consola->alto) return;
    COORD posicion = {0, (SHORT)y};
    DWORD escritos = 0;
    FillConsoleOutputCharacterA(consola->salida, ' ', (DWORD)consola->ancho, posicion, &escritos);
    FillConsoleOutputAttribute(consola->salida, COLOR_NORMAL, (DWORD)consola->ancho, posicion, &escritos);
}

void consola_estado(Consola *consola, const char *texto, WORD color) {
    if (consola == NULL) return;
    limpiar_linea(consola, consola->alto - 1);
    consola_texto_color(consola, 1, consola->alto - 1, texto, color);
}

int consola_tecla(Consola *consola) {
    (void)consola;
    int c = _getch();
    if (c == 0 || c == 224) {
        int extendida = _getch();
        switch (extendida) {
            case 72: return TECLA_ARRIBA;
            case 80: return TECLA_ABAJO;
            case 75: return TECLA_IZQUIERDA;
            case 77: return TECLA_DERECHA;
            case 71: return TECLA_INICIO;
            case 79: return TECLA_FIN;
            case 73: return TECLA_REPAG;
            case 81: return TECLA_AVPAG;
            default: return TECLA_NINGUNA;
        }
    }
    if (c == 13) return TECLA_ENTER;
    if (c == 27) return TECLA_ESC;
    if (c == 9) return TECLA_TAB;
    if (c == 8) return TECLA_BACKSPACE;
    return tolower(c);
}

static size_t utf8_desde_wchar(wchar_t caracter, char *salida, size_t tam) {
    unsigned int cp = (unsigned int)caracter;
    if (cp < 0x80) {
        if (tam < 2) return 0;
        salida[0] = (char)cp;
        salida[1] = '\0';
        return 1;
    }
    if (cp < 0x800) {
        if (tam < 3) return 0;
        salida[0] = (char)(0xC0 | (cp >> 6));
        salida[1] = (char)(0x80 | (cp & 0x3F));
        salida[2] = '\0';
        return 2;
    }
    if (tam < 4) return 0;
    salida[0] = (char)(0xE0 | (cp >> 12));
    salida[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    salida[2] = (char)(0x80 | (cp & 0x3F));
    salida[3] = '\0';
    return 3;
}

static size_t utf8_quitar_ultimo(char *texto, size_t largo) {
    if (largo == 0) return 0;
    size_t i = largo - 1;
    while (i > 0 && ((unsigned char)texto[i] & 0xC0) == 0x80) {
        i--;
    }
    texto[i] = '\0';
    return i;
}

bool consola_linea(Consola *consola, int x, int y, const char *etiqueta, char *buffer, size_t tam) {
    if (consola == NULL || buffer == NULL || tam == 0) {
        return false;
    }
    const char *rotulo = etiqueta == NULL ? "" : etiqueta;
    limpiar_linea(consola, y);
    consola_texto(consola, x, y, rotulo);
    int columna = x + ancho_visible(rotulo);
    int limite = consola->ancho - 1;

    char temporal[1024];
    temporal[0] = '\0';
    size_t largo = 0;
    COORD posicion = {(SHORT)columna, (SHORT)y};
    SetConsoleCursorPosition(consola->salida, posicion);
    CONSOLE_CURSOR_INFO cursor;
    bool cursor_visible = false;
    if (GetConsoleCursorInfo(consola->salida, &cursor)) {
        cursor_visible = cursor.bVisible != FALSE;
        cursor.bVisible = TRUE;
        SetConsoleCursorInfo(consola->salida, &cursor);
    }

    for (;;) {
        wint_t entrada = _getwch();
        if (entrada == 0 || entrada == 0xE0) {
            (void)_getwch();
            continue;
        }
        if (entrada == L'\r' || entrada == L'\n' || entrada == L'\t') {
            break;
        }
        if (entrada == 27) {
            buffer[0] = '\0';
            if (GetConsoleCursorInfo(consola->salida, &cursor)) {
                cursor.bVisible = cursor_visible;
                SetConsoleCursorInfo(consola->salida, &cursor);
            }
            return false;
        }
        if (entrada == 8) {
            if (largo > 0) {
                largo = utf8_quitar_ultimo(temporal, largo);
                if (columna > x) columna--;
                COORD borrar = {(SHORT)columna, (SHORT)y};
                SetConsoleCursorPosition(consola->salida, borrar);
                fputs(" ", stdout);
                fflush(stdout);
                SetConsoleCursorPosition(consola->salida, borrar);
            }
            continue;
        }
        if (entrada < 32) {
            continue;
        }
        char utf8[8];
        size_t bytes = utf8_desde_wchar((wchar_t)entrada, utf8, sizeof(utf8));
        if (bytes == 0 || columna >= limite) {
            continue;
        }
        if (largo + bytes >= sizeof(temporal) || largo + bytes >= tam) {
            continue;
        }
        memcpy(temporal + largo, utf8, bytes + 1);
        largo += bytes;
        fputs(utf8, stdout);
        fflush(stdout);
        columna++;
    }

    if (GetConsoleCursorInfo(consola->salida, &cursor)) {
        cursor.bVisible = cursor_visible;
        SetConsoleCursorInfo(consola->salida, &cursor);
    }
    texto_copiar(buffer, tam, temporal);
    texto_recortar(buffer);
    return true;
}

bool consola_linea_defecto(Consola *consola, int x, int y, const char *etiqueta,
                           char *buffer, size_t tam, const char *defecto) {
    char etiqueta_defecto[256];
    if (defecto != NULL && defecto[0] != '\0') {
        snprintf(etiqueta_defecto, sizeof(etiqueta_defecto), "%s [%s]: ", etiqueta, defecto);
    } else {
        snprintf(etiqueta_defecto, sizeof(etiqueta_defecto), "%s: ", etiqueta);
    }
    char temporal[512];
    if (!consola_linea(consola, x, y, etiqueta_defecto, temporal, sizeof(temporal))) {
        return false;
    }
    if (temporal[0] == '\0' && defecto != NULL) {
        texto_copiar(buffer, tam, defecto);
    } else {
        texto_copiar(buffer, tam, temporal);
    }
    return true;
}

void consola_pausa(Consola *consola) {
    if (consola == NULL) return;
    consola_texto(consola, 2, consola->alto - 3, "Presione una tecla para continuar...");
    (void)consola_tecla(consola);
}

void consola_mensaje(Consola *consola, const char *texto, WORD color) {
    if (consola == NULL) return;
    limpiar_linea(consola, consola->alto - 3);
    consola_texto_color(consola, 2, consola->alto - 3, texto, color);
}

bool consola_confirmar(Consola *consola, const char *pregunta) {
    if (consola == NULL) return false;
    char buffer[16];
    char etiqueta[256];
    snprintf(etiqueta, sizeof(etiqueta), "%s (s/N): ", pregunta);
    limpiar_linea(consola, consola->alto - 3);
    if (!consola_linea(consola, 2, consola->alto - 3, etiqueta, buffer, sizeof(buffer))) {
        return false;
    }
    return buffer[0] == 's' || buffer[0] == 'S';
}
