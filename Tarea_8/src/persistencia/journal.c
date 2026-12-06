#include "journal.h"

#include <string.h>

#include "cJSON.h"
#include "persistencia/archivo.h"
#include "persistencia/json.h"
#include "util/memoria.h"
#include "util/texto.h"

static const char *estado_de(cJSON *raiz) {
    const cJSON *estado = cJSON_GetObjectItemCaseSensitive(raiz, "estado");
    if (cJSON_IsString(estado) && estado->valuestring != NULL) {
        return estado->valuestring;
    }
    return NULL;
}

bool journal_validar_documento(const char *texto, bool *pendiente, Error *error) {
    if (texto == NULL) {
        error_definir(error, ERR_JSON, "Journal vacio", "journal");
        return false;
    }
    const char *fin = NULL;
    cJSON *raiz = cJSON_ParseWithOpts(texto, &fin, 1);
    if (raiz == NULL || fin == NULL || *fin != '\0' || !cJSON_IsObject(raiz)) {
        cJSON_Delete(raiz);
        error_definir(error, ERR_JSON, "Journal invalido", "journal");
        return false;
    }
    const cJSON *version = cJSON_GetObjectItemCaseSensitive(raiz, "version");
    const char *estado = estado_de(raiz);
    bool valido = cJSON_IsNumber(version) && version->valueint == 1 && estado != NULL;
    if (valido && strcmp(estado, "PENDIENTE") == 0) {
        const cJSON *tipo = cJSON_GetObjectItemCaseSensitive(raiz, "tipo");
        const cJSON *timestamp = cJSON_GetObjectItemCaseSensitive(raiz, "timestamp");
        const cJSON *ids = cJSON_GetObjectItemCaseSensitive(raiz, "ids_reservados");
        const cJSON *objetivos = cJSON_GetObjectItemCaseSensitive(raiz, "siguiente_id_objetivo");
        const cJSON *payload = cJSON_GetObjectItemCaseSensitive(raiz, "payload");
        const cJSON *evento = cJSON_GetObjectItemCaseSensitive(raiz, "evento");
        valido = cJSON_IsString(tipo) && tipo->valuestring != NULL &&
                 cJSON_IsString(timestamp) && timestamp->valuestring != NULL &&
                 cJSON_IsObject(ids) && cJSON_IsObject(objetivos) &&
                 cJSON_IsObject(payload) && cJSON_IsObject(evento);
        if (valido) {
            *pendiente = true;
        }
    } else if (valido && strcmp(estado, "LIMPIO") == 0) {
        *pendiente = false;
    } else {
        valido = false;
    }
    cJSON_Delete(raiz);
    if (!valido) {
        error_definir(error, ERR_JSON, "El journal no cumple el esquema", "journal");
        return false;
    }
    return true;
}

static bool journal_escribir_limpio_en(Journal *journal, FechaHora timestamp, Error *error) {
    char ts[20];
    fecha_hora_formatear(timestamp, ts, sizeof(ts));
    cJSON *raiz = cJSON_CreateObject();
    if (raiz == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo crear el journal limpio", NULL);
        return false;
    }
    cJSON_AddNumberToObject(raiz, "version", 1);
    cJSON_AddStringToObject(raiz, "estado", "LIMPIO");
    cJSON_AddStringToObject(raiz, "actualizado", ts);
    char *texto = cJSON_Print(raiz);
    cJSON_Delete(raiz);
    if (texto == NULL) {
        error_definir(error, ERR_MEMORIA, "No se pudo serializar el journal limpio", NULL);
        return false;
    }
    bool ok = archivo_escribir_atomico(journal->ruta, texto, error);
    cJSON_free(texto);
    if (ok) {
        journal->pendiente = false;
        mem_liberar(journal->documento);
        journal->documento = NULL;
    }
    return ok;
}

bool journal_inicializar(Journal *journal, const char *directorio, Error *error) {
    if (journal == NULL || directorio == NULL) {
        error_definir(error, ERR_INTERNO, "Journal o directorio nulo", NULL);
        return false;
    }
    memset(journal, 0, sizeof(*journal));
    ruta_unir(journal->ruta, sizeof(journal->ruta), directorio, "journal.json");
    ruta_unir(journal->ruta_bak, sizeof(journal->ruta_bak), directorio, "journal.json.bak");
    if (!archivo_existe(journal->ruta)) {
        FechaHora ahora;
        fecha_hora_ahora(&ahora);
        return journal_escribir_limpio_en(journal, ahora, error);
    }
    return journal_recargar(journal, error);
}

void journal_liberar(Journal *journal) {
    if (journal == NULL) {
        return;
    }
    mem_liberar(journal->documento);
    journal->documento = NULL;
    journal->pendiente = false;
}

bool journal_recargar(Journal *journal, Error *error) {
    if (journal == NULL) {
        error_definir(error, ERR_INTERNO, "Journal nulo", NULL);
        return false;
    }
    mem_liberar(journal->documento);
    journal->documento = NULL;
    journal->pendiente = false;

    char *texto = NULL;
    Error local;
    error_limpiar(&local);
    bool leido = archivo_leer_texto(journal->ruta, 64u * 1024u, &texto, &local);
    bool pendiente = false;
    bool valido = leido && journal_validar_documento(texto, &pendiente, &local);
    if (!valido) {
        mem_liberar(texto);
        texto = NULL;
        error_limpiar(&local);
        if (archivo_existe(journal->ruta_bak) &&
            archivo_leer_texto(journal->ruta_bak, 64u * 1024u, &texto, &local) &&
            journal_validar_documento(texto, &pendiente, &local)) {
            Error copia;
            error_limpiar(&copia);
            (void)archivo_escribir_atomico(journal->ruta, texto, &copia);
            valido = true;
        } else {
            mem_liberar(texto);
            texto = NULL;
            error_definir(error, ERR_JSON, "El journal y su respaldo son invalidos", "journal");
            return false;
        }
    }
    journal->pendiente = pendiente;
    journal->documento = texto;
    return true;
}

bool journal_escribir_pendiente(Journal *journal, const char *documento, Error *error) {
    if (journal == NULL || documento == NULL) {
        error_definir(error, ERR_INTERNO, "Journal o documento nulo", NULL);
        return false;
    }
    bool pendiente = false;
    if (!journal_validar_documento(documento, &pendiente, error) || !pendiente) {
        error_definir(error, ERR_JSON, "El journal pendiente no cumple el esquema", "journal");
        return false;
    }
    if (!archivo_escribir_atomico(journal->ruta, documento, error)) {
        return false;
    }
    char *copia = (char *)mem_reservar(strlen(documento) + 1, error);
    if (copia == NULL) {
        return false;
    }
    strcpy(copia, documento);
    mem_liberar(journal->documento);
    journal->documento = copia;
    journal->pendiente = true;
    return true;
}

bool journal_escribir_limpio(Journal *journal, FechaHora timestamp, Error *error) {
    if (journal == NULL) {
        error_definir(error, ERR_INTERNO, "Journal nulo", NULL);
        return false;
    }
    return journal_escribir_limpio_en(journal, timestamp, error);
}

bool journal_esta_pendiente(const Journal *journal) {
    return journal != NULL && journal->pendiente;
}

const char *journal_documento_pendiente(const Journal *journal) {
    if (journal == NULL || !journal->pendiente) {
        return NULL;
    }
    return journal->documento;
}
