#include "tui.h"

#include <stdio.h>
#include <string.h>

#include "ui/comun.h"
#include "ui/pantallas.h"

typedef struct OpcionMenu {
    const char *etiqueta;
    char tecla;
} OpcionMenu;

static const OpcionMenu OPCIONES[] = {
    {"Panel principal", '1'},
    {"Libros", '2'},
    {"Estudiantes", '3'},
    {"Empleados", '4'},
    {"Prestamos", '5'},
    {"Devoluciones", '6'},
    {"Historial de movimientos", '7'},
    {"Reportes", '8'},
    {"Configuracion", '9'},
    {"Salir del sistema", '0'}
};

static const int TOTAL_OPCIONES = (int)(sizeof(OPCIONES) / sizeof(OPCIONES[0]));

static void dibujar_resumen_rapido(Interfaz *ui) {
    Consola *c = &ui->consola;
    int x = 55;
    if (x >= c->ancho - 25) return;
    int fila = 8;
    consola_texto_color(c, x, fila++, "Resumen rapido", COLOR_TITULO);
    consola_separador(c, x, fila++, c->ancho - x - 3);
    char linea[160];
    snprintf(linea, sizeof(linea), "Libros activos:      %zu", app_libros_operativos(ui->app));
    consola_texto(c, x, fila++, linea);
    snprintf(linea, sizeof(linea), "Estudiantes:         %zu", app_estudiantes_operativos(ui->app));
    consola_texto(c, x, fila++, linea);
    snprintf(linea, sizeof(linea), "Empleados:           %zu", app_empleados_operativos(ui->app));
    consola_texto(c, x, fila++, linea);
    snprintf(linea, sizeof(linea), "Prestamos activos:   %zu", app_prestamos_activos(ui->app));
    consola_texto(c, x, fila++, linea);

    size_t vencidos = 0;
    Fecha hoy = fecha_hoy();
    for (size_t i = 0; i < app_prestamos_total(ui->app); i++) {
        if (app_prestamo_vencido(app_prestamo_indice(ui->app, i), hoy)) vencidos++;
    }
    snprintf(linea, sizeof(linea), "Prestamos vencidos:  %zu", vencidos);
    consola_texto_color(c, x, fila++, linea, vencidos > 0 ? COLOR_ERROR : COLOR_NORMAL);
    fila++;
    snprintf(linea, sizeof(linea), "Responsable actual: %s",
             app_empleado_por_id(ui->app, app_empleado_actual(ui->app)) != NULL
                 ? app_empleado_por_id(ui->app, app_empleado_actual(ui->app))->nombre
                 : "sin asignar");
    consola_texto_color(c, x, fila++, linea, COLOR_TENUE);
    if (app_solo_lectura(ui->app)) {
        consola_texto_color(c, x, fila++, "ALMACEN EN SOLO LECTURA", COLOR_ERROR);
    }
    if (app_advertencia(ui->app)[0] != '\0') {
        char recortado[128];
        ui_recortar(app_advertencia(ui->app), recortado, sizeof(recortado),
                    (size_t)(c->ancho - x - 3));
        consola_texto_color(c, x, fila++, recortado, COLOR_AVISO);
    }
}

static void dibujar_menu(Interfaz *ui, int seleccion) {
    Consola *c = &ui->consola;
    ui_encabezado(ui, "Inicio", "Menu principal");
    consola_texto_color(c, 3, 6, "MENU PRINCIPAL", COLOR_TITULO);
    consola_caja(c, 3, 8, 48, 13, "Modulos");
    for (int i = 0; i < TOTAL_OPCIONES; i++) {
        char linea[120];
        snprintf(linea, sizeof(linea), "%s[%c] %s", i == seleccion ? "> " : "  ",
                 OPCIONES[i].tecla, OPCIONES[i].etiqueta);
        consola_texto_color(c, 5, 9 + i, linea,
                            i == seleccion ? COLOR_DESTACADO : COLOR_NORMAL);
    }
    dibujar_resumen_rapido(ui);
    ui_pie(ui, "Flechas: mover  Enter: abrir  1-9/0: acceso directo  ?: ayuda  Esc: salir");
}

static void mostrar_ayuda(Interfaz *ui) {
    ui_encabezado(ui, "Inicio > Ayuda", "Ayuda de navegacion");
    int fila = 7;
    consola_texto_color(&ui->consola, 3, fila++, "Teclas generales", COLOR_TITULO);
    consola_separador(&ui->consola, 3, fila++, 60);
    consola_texto(&ui->consola, 4, fila++, "Flechas arriba/abajo: mover la seleccion o el foco.");
    consola_texto(&ui->consola, 4, fila++, "Inicio / Fin: ir al primer o ultimo elemento.");
    consola_texto(&ui->consola, 4, fila++, "RePag / AvPag: avanzar o retroceder una pagina.");
    consola_texto(&ui->consola, 4, fila++, "Enter: abrir, confirmar o guardar.");
    consola_texto(&ui->consola, 4, fila++, "Esc: cancelar la captura o volver a la pantalla anterior.");
    consola_texto(&ui->consola, 4, fila++, "Tab: aceptar el campo actual y pasar al siguiente.");
    fila++;
    consola_texto_color(&ui->consola, 3, fila++, "En listados", COLOR_TITULO);
    consola_separador(&ui->consola, 3, fila++, 60);
    consola_texto(&ui->consola, 4, fila++, "N: crear    E/Enter: editar    B: dar de baja");
    consola_texto(&ui->consola, 4, fila++, "/: buscar   C: limpiar filtro   T: mostrar bajas");
    consola_texto(&ui->consola, 4, fila++, "En prestamos: D devuelve, M cambia el filtro.");
    fila++;
    consola_texto_color(&ui->consola, 3, fila++, "Nota", COLOR_TITULO);
    consola_separador(&ui->consola, 3, fila++, 60);
    consola_texto(&ui->consola, 4, fila++,
                  "Todas las operaciones se guardan de inmediato en archivos JSON.");
    consola_texto(&ui->consola, 4, fila++,
                  "Las bajas son logicas: conservan el historial y las referencias.");
    ui_pie(ui, "Presione cualquier tecla para volver");
    (void)consola_tecla(&ui->consola);
}

static bool confirmar_salida(Interfaz *ui) {
    if (!ui_confirmar(ui, "Desea salir del sistema?")) {
        return false;
    }
    if (app_solo_lectura(ui->app)) {
        return ui_confirmar(ui, "Hay advertencias de almacenamiento. Salir de todos modos?");
    }
    return true;
}

static void abrir_opcion(Interfaz *ui, int indice) {
    switch (indice) {
        case 0: pantalla_panel(ui); break;
        case 1: pantalla_libros(ui); break;
        case 2: pantalla_estudiantes(ui); break;
        case 3: pantalla_empleados(ui); break;
        case 4: pantalla_prestamos(ui); break;
        case 5: pantalla_devoluciones(ui); break;
        case 6: pantalla_historial(ui); break;
        case 7: pantalla_reportes(ui); break;
        case 8: pantalla_configuracion(ui); break;
        default: break;
    }
}

int tui_ejecutar(App *app) {
    if (app == NULL) {
        return 1;
    }
    Interfaz ui;
    if (!ui_iniciar(&ui, app)) {
        fprintf(stderr, "No se pudo inicializar la consola interactiva.\n");
        return 1;
    }

    int seleccion = 0;
    bool salir = false;
    while (!salir) {
        consola_actualizar_tamano(&ui.consola);
        if (!ui_tamano_adecuado(&ui)) {
            ui_pantalla_tamano(&ui);
            continue;
        }
        dibujar_menu(&ui, seleccion);
        int tecla = consola_tecla(&ui.consola);
        switch (tecla) {
            case TECLA_ARRIBA:
                seleccion = (seleccion + TOTAL_OPCIONES - 1) % TOTAL_OPCIONES;
                break;
            case TECLA_ABAJO:
                seleccion = (seleccion + 1) % TOTAL_OPCIONES;
                break;
            case TECLA_INICIO:
                seleccion = 0;
                break;
            case TECLA_FIN:
                seleccion = TOTAL_OPCIONES - 1;
                break;
            case TECLA_ESC:
            case 'q':
                if (confirmar_salida(&ui)) {
                    salir = true;
                }
                break;
            case '?':
                mostrar_ayuda(&ui);
                break;
            case TECLA_ENTER:
                if (seleccion == TOTAL_OPCIONES - 1) {
                    if (confirmar_salida(&ui)) salir = true;
                } else {
                    abrir_opcion(&ui, seleccion);
                }
                break;
            default:
                if (tecla >= '0' && tecla <= '9') {
                    if (tecla == '0') {
                        if (confirmar_salida(&ui)) salir = true;
                    } else {
                        seleccion = tecla - '1';
                        abrir_opcion(&ui, seleccion);
                    }
                }
                break;
        }
    }

    ui_cerrar(&ui);
    return 0;
}
