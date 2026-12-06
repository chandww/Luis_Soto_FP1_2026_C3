#include "error.h"

#include <string.h>

void error_limpiar(Error *error) {
    if (error == NULL) {
        return;
    }
    error->codigo = ERR_OK;
    error->mensaje[0] = '\0';
    error->campo[0] = '\0';
    error->sistema = 0;
}

void error_definir(Error *error, CodigoError codigo, const char *mensaje, const char *campo) {
    if (error == NULL) {
        return;
    }
    error->codigo = codigo;
    if (mensaje != NULL) {
        strncpy(error->mensaje, mensaje, sizeof(error->mensaje) - 1);
        error->mensaje[sizeof(error->mensaje) - 1] = '\0';
    } else {
        error->mensaje[0] = '\0';
    }
    if (campo != NULL) {
        strncpy(error->campo, campo, sizeof(error->campo) - 1);
        error->campo[sizeof(error->campo) - 1] = '\0';
    } else {
        error->campo[0] = '\0';
    }
}

const char *error_texto(CodigoError codigo) {
    switch (codigo) {
        case ERR_OK: return "Sin error";
        case ERR_MEMORIA: return "Memoria insuficiente";
        case ERR_VALIDACION: return "Datos invalidos";
        case ERR_NO_ENCONTRADO: return "Registro no encontrado";
        case ERR_DUPLICADO: return "Registro duplicado";
        case ERR_CONFLICTO: return "Conflicto de integridad";
        case ERR_IO: return "Error de lectura o escritura";
        case ERR_JSON: return "JSON invalido";
        case ERR_CONFIGURACION: return "Error de configuracion";
        case ERR_UI: return "Error de interfaz";
        case ERR_INTERNO: return "Error interno";
        default: return "Error desconocido";
    }
}
