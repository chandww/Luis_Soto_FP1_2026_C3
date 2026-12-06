#include "archivo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "util/memoria.h"
#include "util/texto.h"

static wchar_t *a_ancho(const char *utf8) {
    if (utf8 == NULL) {
        return NULL;
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    if (n <= 0) {
        return NULL;
    }
    wchar_t *ancho = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
    if (ancho == NULL) {
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, ancho, n) <= 0) {
        free(ancho);
        return NULL;
    }
    return ancho;
}

static char *a_utf8(const wchar_t *ancho) {
    int n = WideCharToMultiByte(CP_UTF8, 0, ancho, -1, NULL, 0, NULL, NULL);
    if (n <= 0) {
        return NULL;
    }
    char *utf8 = (char *)malloc((size_t)n);
    if (utf8 == NULL) {
        return NULL;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, ancho, -1, utf8, n, NULL, NULL) <= 0) {
        free(utf8);
        return NULL;
    }
    return utf8;
}

bool archivo_existe(const char *ruta) {
    if (ruta == NULL || ruta[0] == '\0') {
        return false;
    }
    wchar_t *ruta_w = a_ancho(ruta);
    if (ruta_w == NULL) {
        return false;
    }
    DWORD atributos = GetFileAttributesW(ruta_w);
    free(ruta_w);
    return atributos != INVALID_FILE_ATTRIBUTES && (atributos & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool directorio_existe(const char *ruta) {
    if (ruta == NULL || ruta[0] == '\0') {
        return false;
    }
    wchar_t *ruta_w = a_ancho(ruta);
    if (ruta_w == NULL) {
        return false;
    }
    DWORD atributos = GetFileAttributesW(ruta_w);
    free(ruta_w);
    return atributos != INVALID_FILE_ATTRIBUTES && (atributos & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool directorio_crear(const char *ruta, Error *error) {
    if (ruta == NULL || ruta[0] == '\0') {
        error_definir(error, ERR_IO, "La ruta del directorio esta vacia", "ruta");
        return false;
    }
    char buffer[1024];
    if (!texto_copiar(buffer, sizeof(buffer), ruta)) {
        error_definir(error, ERR_IO, "La ruta del directorio es demasiado larga", "ruta");
        return false;
    }
    size_t largo = strlen(buffer);
    for (size_t i = 1; i < largo; i++) {
        if (buffer[i] == '/' || buffer[i] == '\\') {
            char guardado = buffer[i];
            buffer[i] = '\0';
            if (strlen(buffer) > 2) {
                wchar_t *parcial = a_ancho(buffer);
                if (parcial != NULL) {
                    if (!CreateDirectoryW(parcial, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
                        DWORD codigo = GetLastError();
                        free(parcial);
                        error_definir(error, ERR_IO, "No se pudo crear un directorio de datos", "ruta");
                        error->sistema = codigo;
                        return false;
                    }
                    free(parcial);
                }
            }
            buffer[i] = guardado;
        }
    }
    wchar_t *completo = a_ancho(buffer);
    if (completo == NULL) {
        error_definir(error, ERR_IO, "No se pudo convertir la ruta", "ruta");
        return false;
    }
    BOOL ok = CreateDirectoryW(completo, NULL);
    DWORD codigo = GetLastError();
    free(completo);
    if (!ok && codigo != ERROR_ALREADY_EXISTS) {
        error_definir(error, ERR_IO, "No se pudo crear el directorio de datos", "ruta");
        error->sistema = codigo;
        return false;
    }
    return true;
}

bool archivo_leer_texto(const char *ruta, size_t limite, char **salida, Error *error) {
    if (ruta == NULL || salida == NULL) {
        error_definir(error, ERR_INTERNO, "Ruta o salida nula", NULL);
        return false;
    }
    *salida = NULL;
    wchar_t *ruta_w = a_ancho(ruta);
    if (ruta_w == NULL) {
        error_definir(error, ERR_IO, "No se pudo convertir la ruta de lectura", "ruta");
        return false;
    }
    HANDLE archivo = CreateFileW(ruta_w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (archivo == INVALID_HANDLE_VALUE) {
        DWORD codigo = GetLastError();
        free(ruta_w);
        error_definir(error, ERR_IO, "No se pudo abrir el archivo de datos", "archivo");
        error->sistema = codigo;
        return false;
    }
    LARGE_INTEGER tamano;
    if (!GetFileSizeEx(archivo, &tamano) || tamano.QuadPart < 0) {
        CloseHandle(archivo);
        free(ruta_w);
        error_definir(error, ERR_IO, "No se pudo obtener el tamano del archivo", "archivo");
        return false;
    }
    if ((unsigned long long)tamano.QuadPart > limite) {
        CloseHandle(archivo);
        free(ruta_w);
        error_definir(error, ERR_IO, "El archivo supera el limite permitido", "archivo");
        return false;
    }
    size_t bytes = (size_t)tamano.QuadPart;
    char *contenido = (char *)mem_reservar(bytes + 1, error);
    if (contenido == NULL) {
        CloseHandle(archivo);
        free(ruta_w);
        return false;
    }
    size_t leido = 0;
    while (leido < bytes) {
        DWORD parcial = 0;
        DWORD pedir = (DWORD)((bytes - leido) > 0x7FFFFFFFu ? 0x7FFFFFFFu : (bytes - leido));
        if (!ReadFile(archivo, contenido + leido, pedir, &parcial, NULL) || parcial == 0) {
            mem_liberar(contenido);
            CloseHandle(archivo);
            free(ruta_w);
            error_definir(error, ERR_IO, "No se pudo leer el archivo completo", "archivo");
            return false;
        }
        leido += parcial;
    }
    CloseHandle(archivo);
    free(ruta_w);
    contenido[bytes] = '\0';
    if (bytes >= 3 && (unsigned char)contenido[0] == 0xEF &&
        (unsigned char)contenido[1] == 0xBB && (unsigned char)contenido[2] == 0xBF) {
        memmove(contenido, contenido + 3, bytes - 2);
    } else if (bytes >= 2 && (((unsigned char)contenido[0] == 0xFF && (unsigned char)contenido[1] == 0xFE) ||
                              ((unsigned char)contenido[0] == 0xFE && (unsigned char)contenido[1] == 0xFF))) {
        mem_liberar(contenido);
        error_definir(error, ERR_JSON, "El archivo usa una codificacion no soportada", "archivo");
        return false;
    }
    *salida = contenido;
    return true;
}

bool archivo_escribir_atomico(const char *ruta, const char *contenido, Error *error) {
    if (ruta == NULL || contenido == NULL) {
        error_definir(error, ERR_INTERNO, "Ruta o contenido nulo", NULL);
        return false;
    }
    char temporal[1024];
    char respaldo[1024];
    if (!texto_copiar(temporal, sizeof(temporal), ruta) ||
        !texto_copiar(respaldo, sizeof(respaldo), ruta)) {
        error_definir(error, ERR_IO, "La ruta es demasiado larga", "ruta");
        return false;
    }
    if (strlen(temporal) + 5 >= sizeof(temporal) || strlen(respaldo) + 5 >= sizeof(respaldo)) {
        error_definir(error, ERR_IO, "La ruta es demasiado larga", "ruta");
        return false;
    }
    strcat(temporal, ".tmp");
    strcat(respaldo, ".bak");

    wchar_t *tmp_w = a_ancho(temporal);
    if (tmp_w == NULL) {
        error_definir(error, ERR_IO, "No se pudo convertir la ruta temporal", "ruta");
        return false;
    }
    HANDLE archivo = CreateFileW(tmp_w, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL);
    if (archivo == INVALID_HANDLE_VALUE) {
        DWORD codigo = GetLastError();
        free(tmp_w);
        error_definir(error, ERR_IO, "No se pudo crear el archivo temporal", "archivo");
        error->sistema = codigo;
        return false;
    }
    size_t total = strlen(contenido);
    size_t escrito = 0;
    BOOL ok = TRUE;
    while (escrito < total) {
        DWORD parcial = 0;
        DWORD pedir = (DWORD)((total - escrito) > 0x7FFFFFFFu ? 0x7FFFFFFFu : (total - escrito));
        if (!WriteFile(archivo, contenido + escrito, pedir, &parcial, NULL) || parcial == 0) {
            ok = FALSE;
            break;
        }
        escrito += parcial;
    }
    if (ok) {
        ok = FlushFileBuffers(archivo);
    }
    DWORD codigo = GetLastError();
    CloseHandle(archivo);
    if (!ok) {
        DeleteFileW(tmp_w);
        free(tmp_w);
        error_definir(error, ERR_IO, "No se pudo escribir el archivo temporal", "archivo");
        error->sistema = codigo;
        return false;
    }

    if (archivo_existe(ruta)) {
        wchar_t *origen_w = a_ancho(ruta);
        wchar_t *bak_w = a_ancho(respaldo);
        if (origen_w != NULL && bak_w != NULL) {
            CopyFileW(origen_w, bak_w, FALSE);
            HANDLE bak = CreateFileW(bak_w, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                     FILE_ATTRIBUTE_NORMAL, NULL);
            if (bak != INVALID_HANDLE_VALUE) {
                FlushFileBuffers(bak);
                CloseHandle(bak);
            }
        }
        free(origen_w);
        free(bak_w);
    }

    wchar_t *destino_w = a_ancho(ruta);
    if (destino_w == NULL) {
        DeleteFileW(tmp_w);
        free(tmp_w);
        error_definir(error, ERR_IO, "No se pudo convertir la ruta final", "ruta");
        return false;
    }
    if (!MoveFileExW(tmp_w, destino_w, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        codigo = GetLastError();
        DeleteFileW(tmp_w);
        free(tmp_w);
        free(destino_w);
        error_definir(error, ERR_IO, "No se pudo reemplazar el archivo de datos", "archivo");
        error->sistema = codigo;
        return false;
    }
    free(tmp_w);
    free(destino_w);
    return true;
}

bool archivo_copiar(const char *origen, const char *destino, Error *error) {
    if (origen == NULL || destino == NULL) {
        error_definir(error, ERR_INTERNO, "Ruta de copia nula", NULL);
        return false;
    }
    wchar_t *origen_w = a_ancho(origen);
    wchar_t *destino_w = a_ancho(destino);
    if (origen_w == NULL || destino_w == NULL) {
        free(origen_w);
        free(destino_w);
        error_definir(error, ERR_IO, "No se pudo convertir la ruta de copia", "ruta");
        return false;
    }
    BOOL ok = CopyFileW(origen_w, destino_w, FALSE);
    DWORD codigo = GetLastError();
    free(origen_w);
    free(destino_w);
    if (!ok) {
        error_definir(error, ERR_IO, "No se pudo copiar el archivo", "archivo");
        error->sistema = codigo;
        return false;
    }
    return true;
}

bool archivo_renombrar(const char *origen, const char *destino, Error *error) {
    if (origen == NULL || destino == NULL) {
        error_definir(error, ERR_INTERNO, "Ruta de renombrado nula", NULL);
        return false;
    }
    wchar_t *origen_w = a_ancho(origen);
    wchar_t *destino_w = a_ancho(destino);
    if (origen_w == NULL || destino_w == NULL) {
        free(origen_w);
        free(destino_w);
        error_definir(error, ERR_IO, "No se pudo convertir la ruta de renombrado", "ruta");
        return false;
    }
    BOOL ok = MoveFileExW(origen_w, destino_w, MOVEFILE_REPLACE_EXISTING);
    DWORD codigo = GetLastError();
    free(origen_w);
    free(destino_w);
    if (!ok) {
        error_definir(error, ERR_IO, "No se pudo mover el archivo", "archivo");
        error->sistema = codigo;
        return false;
    }
    return true;
}

bool archivo_eliminar(const char *ruta) {
    if (ruta == NULL) {
        return false;
    }
    wchar_t *ruta_w = a_ancho(ruta);
    if (ruta_w == NULL) {
        return false;
    }
    BOOL ok = DeleteFileW(ruta_w);
    free(ruta_w);
    return ok != 0;
}

void ruta_unir(char *destino, size_t tam, const char *directorio, const char *nombre) {
    if (destino == NULL || tam == 0) {
        return;
    }
    if (directorio == NULL || directorio[0] == '\0') {
        snprintf(destino, tam, "%s", nombre == NULL ? "" : nombre);
        return;
    }
    char ultimo = directorio[strlen(directorio) - 1];
    if (ultimo == '\\' || ultimo == '/') {
        snprintf(destino, tam, "%s%s", directorio, nombre == NULL ? "" : nombre);
    } else {
        snprintf(destino, tam, "%s\\%s", directorio, nombre == NULL ? "" : nombre);
    }
}

bool ruta_por_defecto(char *destino, size_t tam, Error *error) {
    if (destino == NULL || tam == 0) {
        error_definir(error, ERR_INTERNO, "Destino de ruta nulo", NULL);
        return false;
    }
    wchar_t local[1024];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, (DWORD)(sizeof(local) / sizeof(local[0])));
    char base[1024];
    if (n == 0 || n >= sizeof(local) / sizeof(local[0])) {
        const char *perfil = getenv("USERPROFILE");
        if (perfil == NULL) {
            error_definir(error, ERR_IO, "No se pudo determinar la carpeta de datos del usuario", "ruta");
            return false;
        }
        snprintf(base, sizeof(base), "%s\\AppData\\Local", perfil);
    } else {
        char *convertida = a_utf8(local);
        if (convertida == NULL) {
            error_definir(error, ERR_IO, "No se pudo convertir la carpeta de datos", "ruta");
            return false;
        }
        snprintf(base, sizeof(base), "%s", convertida);
        free(convertida);
    }
    snprintf(destino, tam, "%s\\SistemaBiblioteca\\data", base);
    return true;
}

void marca_tiempo_archivo(char *destino, size_t tam) {
    if (destino == NULL || tam == 0) {
        return;
    }
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);
    if (local == NULL) {
        snprintf(destino, tam, "00000000-000000");
        return;
    }
    snprintf(destino, tam, "%04d%02d%02d-%02d%02d%02d",
             local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
             local->tm_hour, local->tm_min, local->tm_sec);
}
