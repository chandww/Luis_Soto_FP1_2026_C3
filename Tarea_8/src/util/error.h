#ifndef BIBLIOTECA_UTIL_ERROR_H
#define BIBLIOTECA_UTIL_ERROR_H

typedef enum {
    ERR_OK = 0,
    ERR_MEMORIA,
    ERR_VALIDACION,
    ERR_NO_ENCONTRADO,
    ERR_DUPLICADO,
    ERR_CONFLICTO,
    ERR_IO,
    ERR_JSON,
    ERR_CONFIGURACION,
    ERR_UI,
    ERR_INTERNO
} CodigoError;

typedef struct Error {
    CodigoError codigo;
    char mensaje[256];
    char campo[64];
    unsigned long sistema;
} Error;

void error_limpiar(Error *error);
void error_definir(Error *error, CodigoError codigo, const char *mensaje, const char *campo);
const char *error_texto(CodigoError codigo);

#endif
