#ifndef BIBLIOTECA_PERSISTENCIA_JOURNAL_H
#define BIBLIOTECA_PERSISTENCIA_JOURNAL_H

#include <stdbool.h>

#include "util/error.h"
#include "util/fechas.h"

typedef struct Journal {
    char ruta[1024];
    char ruta_bak[1024];
    bool pendiente;
    char *documento;
} Journal;

bool journal_inicializar(Journal *journal, const char *directorio, Error *error);
void journal_liberar(Journal *journal);
bool journal_recargar(Journal *journal, Error *error);
bool journal_escribir_pendiente(Journal *journal, const char *documento, Error *error);
bool journal_escribir_limpio(Journal *journal, FechaHora timestamp, Error *error);
bool journal_esta_pendiente(const Journal *journal);
const char *journal_documento_pendiente(const Journal *journal);
bool journal_validar_documento(const char *texto, bool *pendiente, Error *error);

#endif
