#ifndef BIBLIOTECA_UTIL_TEXTO_H
#define BIBLIOTECA_UTIL_TEXTO_H

#include <stdbool.h>
#include <stddef.h>

bool texto_copiar(char *destino, size_t capacidad, const char *origen);
void texto_recortar(char *texto);
bool texto_comparar_ci(const char *a, const char *b);
bool texto_contiene_ci(const char *texto, const char *busqueda);

#endif
