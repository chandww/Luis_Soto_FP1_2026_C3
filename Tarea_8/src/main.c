#include <stdio.h>
#include <string.h>

#include "app.h"
#include "ui/tui.h"
#include "util/error.h"

#define VERSION_SISTEMA "1.0.0"

static void imprimir_ayuda(const char *programa) {
    printf("Sistema de Gestion de Biblioteca %s\n\n", VERSION_SISTEMA);
    printf("Uso: %s [opciones]\n\n", programa);
    printf("Opciones:\n");
    printf("  --datos <ruta>   Directorio donde se guardan los archivos JSON.\n");
    printf("                   Por defecto: %%LOCALAPPDATA%%\\SistemaBiblioteca\\data\n");
    printf("  --ayuda, -h      Muestra esta ayuda y termina.\n");
    printf("  --version        Muestra la version del sistema y termina.\n\n");
    printf("Teclas principales:\n");
    printf("  Flechas          Mover la seleccion.\n");
    printf("  Enter            Abrir, confirmar o guardar.\n");
    printf("  Esc              Cancelar la captura o volver atras.\n");
    printf("  N / E / B        Crear, editar o dar de baja en los listados.\n");
    printf("  ?                Ayuda de navegacion en el menu principal.\n");
}

static const char *valor_opcion(const char *argumento, const char *nombre) {
    size_t largo = strlen(nombre);
    if (strncmp(argumento, nombre, largo) == 0 && argumento[largo] == '=') {
        return argumento + largo + 1;
    }
    return NULL;
}

int main(int argc, char **argv) {
    const char *ruta_datos = NULL;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--ayuda") == 0 || strcmp(arg, "-h") == 0 ||
            strcmp(arg, "/?") == 0) {
            imprimir_ayuda(argv[0]);
            return 0;
        }
        if (strcmp(arg, "--version") == 0 || strcmp(arg, "-v") == 0) {
            printf("Sistema de Gestion de Biblioteca %s\n", VERSION_SISTEMA);
            return 0;
        }
        if (strcmp(arg, "--datos") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --datos requiere una ruta.\n");
                return 2;
            }
            ruta_datos = argv[++i];
            continue;
        }
        const char *valor = valor_opcion(arg, "--datos");
        if (valor != NULL) {
            if (valor[0] == '\0') {
                fprintf(stderr, "Error: --datos requiere una ruta.\n");
                return 2;
            }
            ruta_datos = valor;
            continue;
        }
        fprintf(stderr, "Error: opcion desconocida '%s'.\n", arg);
        fprintf(stderr, "Use --ayuda para ver las opciones disponibles.\n");
        return 2;
    }

    App app;
    Error error;
    error_limpiar(&error);
    if (!app_iniciar(&app, ruta_datos, &error)) {
        fprintf(stderr, "No se pudo iniciar el sistema: %s\n",
                error.mensaje[0] != '\0' ? error.mensaje : "error desconocido");
        return 1;
    }

    int codigo = tui_ejecutar(&app);
    app_cerrar(&app);
    return codigo;
}
