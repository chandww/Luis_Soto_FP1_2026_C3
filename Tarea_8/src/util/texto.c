#include "texto.h"

#include <ctype.h>
#include <string.h>

bool texto_copiar(char *destino, size_t capacidad, const char *origen) {
    if (destino == NULL || capacidad == 0) {
        return false;
    }
    if (origen == NULL) {
        destino[0] = '\0';
        return false;
    }
    size_t largo = strlen(origen);
    if (largo >= capacidad) {
        largo = capacidad - 1;
        while (largo > 0 && ((unsigned char)origen[largo] & 0xC0) == 0x80) {
            largo--;
        }
    }
    memcpy(destino, origen, largo);
    destino[largo] = '\0';
    return strlen(origen) < capacidad;
}

void texto_recortar(char *texto) {
    if (texto == NULL) {
        return;
    }
    char *inicio = texto;
    while (*inicio != '\0' && isspace((unsigned char)*inicio)) {
        inicio++;
    }
    if (inicio != texto) {
        memmove(texto, inicio, strlen(inicio) + 1);
    }
    size_t largo = strlen(texto);
    while (largo > 0 && isspace((unsigned char)texto[largo - 1])) {
        texto[--largo] = '\0';
    }
}

static int minuscula(int c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

bool texto_comparar_ci(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return a == b;
    }
    while (*a != '\0' && *b != '\0') {
        if (minuscula((unsigned char)*a) != minuscula((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

bool texto_contiene_ci(const char *texto, const char *busqueda) {
    if (texto == NULL || busqueda == NULL || *busqueda == '\0') {
        return true;
    }
    size_t largo = strlen(busqueda);
    for (const char *p = texto; *p != '\0'; p++) {
        size_t i = 0;
        while (i < largo && p[i] != '\0' &&
               minuscula((unsigned char)p[i]) == minuscula((unsigned char)busqueda[i])) {
            i++;
        }
        if (i == largo) {
            return true;
        }
    }
    return false;
}
