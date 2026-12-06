#include "validacion.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "texto.h"

bool validar_campo(const char *texto, size_t maximo, const char *campo, Error *error) {
    if (texto == NULL) {
        error_definir(error, ERR_VALIDACION, "El campo es obligatorio", campo);
        return false;
    }
    size_t largo = strlen(texto);
    if (largo == 0) {
        error_definir(error, ERR_VALIDACION, "El campo es obligatorio", campo);
        return false;
    }
    if (largo > maximo) {
        error_definir(error, ERR_VALIDACION, "El campo supera la longitud maxima", campo);
        return false;
    }
    for (size_t i = 0; i < largo; i++) {
        unsigned char c = (unsigned char)texto[i];
        if (c < 0x20 && c != '\t') {
            error_definir(error, ERR_VALIDACION, "El campo contiene caracteres de control", campo);
            return false;
        }
    }
    return true;
}

bool validar_isbn(const char *isbn, Error *error) {
    if (isbn == NULL) {
        error_definir(error, ERR_VALIDACION, "El ISBN es obligatorio", "isbn");
        return false;
    }
    char limpio[14];
    size_t n = 0;
    for (const char *p = isbn; *p != '\0'; p++) {
        if (*p == '-' || *p == ' ') {
            continue;
        }
        if (!isdigit((unsigned char)*p) && !(*p == 'X' || *p == 'x')) {
            error_definir(error, ERR_VALIDACION, "El ISBN contiene caracteres invalidos", "isbn");
            return false;
        }
        if (n >= 13) {
            error_definir(error, ERR_VALIDACION, "El ISBN es demasiado largo", "isbn");
            return false;
        }
        limpio[n++] = (char)toupper((unsigned char)*p);
    }
    limpio[n] = '\0';
    if (n == 10) {
        int suma = 0;
        for (int i = 0; i < 10; i++) {
            if (limpio[i] == 'X' && i != 9) {
                error_definir(error, ERR_VALIDACION, "La X solo es valida al final del ISBN-10", "isbn");
                return false;
            }
            int valor = (limpio[i] == 'X') ? 10 : (limpio[i] - '0');
            suma += valor * (10 - i);
        }
        if (suma % 11 != 0) {
            error_definir(error, ERR_VALIDACION, "El digito verificador del ISBN-10 no coincide", "isbn");
            return false;
        }
        return true;
    }
    if (n == 13) {
        int suma = 0;
        for (int i = 0; i < 13; i++) {
            if (!isdigit((unsigned char)limpio[i])) {
                error_definir(error, ERR_VALIDACION, "El ISBN-13 solo admite digitos", "isbn");
                return false;
            }
            int valor = limpio[i] - '0';
            suma += (i % 2 == 0) ? valor : valor * 3;
        }
        if (suma % 10 != 0) {
            error_definir(error, ERR_VALIDACION, "El digito verificador del ISBN-13 no coincide", "isbn");
            return false;
        }
        return true;
    }
    error_definir(error, ERR_VALIDACION, "El ISBN debe tener 10 o 13 caracteres", "isbn");
    return false;
}

bool validar_correo(const char *correo, Error *error) {
    if (!validar_campo(correo, 120, "correo", error)) {
        return false;
    }
    const char *arroba = strchr(correo, '@');
    if (arroba == NULL || arroba == correo || strchr(arroba + 1, '@') != NULL) {
        error_definir(error, ERR_VALIDACION, "El correo debe tener una sola @", "correo");
        return false;
    }
    const char *punto = strchr(arroba + 1, '.');
    if (punto == NULL || punto == arroba + 1 || punto[1] == '\0') {
        error_definir(error, ERR_VALIDACION, "El correo debe tener un dominio valido", "correo");
        return false;
    }
    for (const char *p = correo; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            error_definir(error, ERR_VALIDACION, "El correo no puede contener espacios", "correo");
            return false;
        }
    }
    return true;
}

bool validar_telefono(const char *telefono, Error *error) {
    if (!validar_campo(telefono, 30, "telefono", error)) {
        return false;
    }
    int digitos = 0;
    for (const char *p = telefono; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            digitos++;
        } else if (*p != '+' && *p != '-' && *p != ' ' && *p != '(' && *p != ')') {
            error_definir(error, ERR_VALIDACION, "El telefono contiene caracteres invalidos", "telefono");
            return false;
        }
    }
    if (digitos < 7 || digitos > 15) {
        error_definir(error, ERR_VALIDACION, "El telefono debe tener entre 7 y 15 digitos", "telefono");
        return false;
    }
    return true;
}

bool validar_entero_rango(int valor, int minimo, int maximo, const char *campo, Error *error) {
    if (valor < minimo || valor > maximo) {
        char mensaje[128];
        snprintf(mensaje, sizeof(mensaje), "El valor debe estar entre %d y %d", minimo, maximo);
        error_definir(error, ERR_VALIDACION, mensaje, campo);
        return false;
    }
    return true;
}
