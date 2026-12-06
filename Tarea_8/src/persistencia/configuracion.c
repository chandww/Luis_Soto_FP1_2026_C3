#include "configuracion.h"

#include <string.h>

#include "persistencia/archivo.h"
#include "persistencia/json.h"
#include "util/memoria.h"
#include "util/texto.h"

void configuracion_por_defecto(Configuracion *config) {
    if (config == NULL) {
        return;
    }
    config->dias_prestamo = 7;
    config->max_prestamos_estudiante = 3;
    texto_copiar(config->tema, sizeof(config->tema), "claro");
    texto_copiar(config->utf8, sizeof(config->utf8), "auto");
    config->respaldo_automatico = false;
}

bool configuracion_validar(const Configuracion *config, Error *error) {
    if (config == NULL) {
        error_definir(error, ERR_INTERNO, "Configuracion nula", NULL);
        return false;
    }
    if (config->dias_prestamo < 1 || config->dias_prestamo > 365) {
        error_definir(error, ERR_VALIDACION, "Los dias de prestamo deben estar entre 1 y 365", "dias_prestamo");
        return false;
    }
    if (config->max_prestamos_estudiante < 1 || config->max_prestamos_estudiante > 50) {
        error_definir(error, ERR_VALIDACION, "El maximo de prestamos debe estar entre 1 y 50", "max_prestamos_estudiante");
        return false;
    }
    if (strcmp(config->tema, "claro") != 0 && strcmp(config->tema, "oscuro") != 0) {
        error_definir(error, ERR_VALIDACION, "El tema debe ser claro u oscuro", "tema");
        return false;
    }
    if (strcmp(config->utf8, "auto") != 0 && strcmp(config->utf8, "si") != 0 && strcmp(config->utf8, "no") != 0) {
        error_definir(error, ERR_VALIDACION, "El modo de caracteres debe ser auto, si o no", "utf8");
        return false;
    }
    return true;
}

bool configuracion_cargar(const char *ruta, Configuracion *config, Error *error) {
    if (ruta == NULL || config == NULL) {
        error_definir(error, ERR_INTERNO, "Ruta o configuracion nula", NULL);
        return false;
    }
    configuracion_por_defecto(config);
    if (!archivo_existe(ruta)) {
        return configuracion_guardar(ruta, config, error);
    }
    char *texto = NULL;
    if (!archivo_leer_texto(ruta, 64u * 1024u, &texto, error)) {
        return false;
    }
    bool ok = json_texto_a_configuracion(texto, config, error);
    mem_liberar(texto);
    return ok;
}

bool configuracion_guardar(const char *ruta, const Configuracion *config, Error *error) {
    if (!configuracion_validar(config, error)) {
        return false;
    }
    char *texto = json_configuracion_a_texto(config, error);
    if (texto == NULL) {
        return false;
    }
    bool ok = archivo_escribir_atomico(ruta, texto, error);
    mem_liberar(texto);
    return ok;
}
