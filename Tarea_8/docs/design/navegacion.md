# Mapa de Navegación de la TUI

## 1. Modelo de navegación

La interfaz usa una pila lógica de un solo nivel: cualquier pantalla abierta desde el menú principal vuelve a él con `Esc` (o al terminar un flujo). Los formularios y las confirmaciones son modales: bloquean el resto de la pantalla hasta que se guardan, se cancelan o fallan.

```text
                         ┌─────────────────────┐
                         │   Menú principal    │
                         └─────────┬───────────┘
       ┌───────────┬───────────┬───┴────┬───────────┬───────────┐
       │           │           │        │           │           │
  ┌────▼───┐  ┌────▼───┐  ┌────▼───┐ ┌──▼────┐  ┌───▼────┐  ┌───▼────┐
  │ Panel  │  │ Libros │  │Estud.  │ │Empl.  │  │Prést.  │  │Devol.  │
  └────┬───┘  └────┬───┘  └────┬───┘ └──┬────┘  └───┬────┘  └───┬────┘
       │           │           │        │           │           │
       │           └───────────┴────────┴───────────┴───────────┘
       │                               │
  ┌────▼────┐  ┌──────────┐  ┌─────────▼────────┐  ┌──────────────┐
  │Vencidos │  │Historial │  │     Reportes     │  │Configuración │
  └─────────┘  └──────────┘  └─────────┬────────┘  └──────┬───────┘
                                       │                  │
                          ┌────────────┴──────────┐   ┌───▼────────┐
                          │ 6 reportes de solo    │   │ Editar /   │
                          │ lectura y rango       │   │ Respaldar  │
                          └───────────────────────┘   └────────────┘
```

El detalle de préstamo, el asistente de alta y la confirmación de devolución son pantallas modales dentro de su módulo.

## 2. Transiciones

| Desde | Acción | Destino | Vuelta |
|---|---|---|---|
| Menú principal | `1` o `Enter` sobre Panel | Panel principal | `Esc`/`Enter` |
| Menú principal | `2` | Libros | `Esc` |
| Menú principal | `3` | Estudiantes | `Esc` |
| Menú principal | `4` | Empleados | `Esc` |
| Menú principal | `5` | Préstamos | `Esc` |
| Menú principal | `6` | Devoluciones | `Esc` |
| Menú principal | `7` | Historial | `Esc` |
| Menú principal | `8` | Reportes | `Esc` |
| Menú principal | `9` | Configuración | `Esc` |
| Menú principal | `0`/`Esc`/opción final | Confirmación de salida | Cancelar vuelve al menú |
| Menú principal | `?` | Ayuda | Cualquier tecla |
| Panel principal | `V` | Reporte de vencidos | `Esc`/`Enter` |
| Panel principal | `L` | Libros | `Esc` |
| Panel principal | `E` | Estudiantes | `Esc` |
| Panel principal | `P` | Préstamos | `Esc` |
| Libros | `N` | Formulario de alta | `Esc` o guardado |
| Libros | `E`/`Enter` | Formulario de edición | `Esc` o guardado |
| Libros | `B` | Confirmación de baja | `s`/`N` |
| Estudiantes | `N` / `E` / `B` | Formulario / edición / baja | `Esc` / confirmación |
| Empleados | `N` / `E` / `B` | Formulario / edición / baja | `Esc` / confirmación |
| Préstamos | `N` | Asistente de alta | `Esc` o guardado |
| Préstamos | `D` | Devolución del préstamo activo | `Esc` o guardado |
| Préstamos | `Enter` | Detalle del préstamo | `Esc`/`Enter` |
| Devoluciones | `Enter`/`D` | Confirmación de devolución | `Esc` o guardado |
| Reportes | `Enter`/`1-6` | Reporte seleccionado | `Esc`/`Enter` |
| Configuración | `E` | Formulario de configuración | `Esc` o guardado |
| Configuración | `R` | Respaldo manual | Cualquier tecla tras el resultado |

## 3. Teclas globales

| Tecla | Constante | Efecto |
|---|---|---|
| Flecha arriba | `TECLA_ARRIBA` | Mueve la selección una fila hacia arriba. |
| Flecha abajo | `TECLA_ABAJO` | Mueve la selección una fila hacia abajo. |
| Inicio | `TECLA_INICIO` | Primer elemento o primera opción. |
| Fin | `TECLA_FIN` | Último elemento o última opción. |
| RePág | `TECLA_REPAG` | Retrocede una página en listados. |
| AvPág | `TECLA_AVPAG` | Avanza una página en listados. |
| Enter | `TECLA_ENTER` | Abre, confirma, guarda o avanza de campo. |
| Esc | `TECLA_ESC` | Cancela la captura o vuelve a la pantalla anterior. |
| Tab | `TECLA_TAB` | Acepta el campo actual y pasa al siguiente. |
| Retroceso | `TECLA_BACKSPACE` | Borra el último carácter del campo. |

Las teclas extendidas se leen con `_getwch()` y se traducen a constantes internas; las teclas no reconocidas se ignoran. No hay soporte de ratón.

## 4. Atajos por contexto

### 4.1 Menú principal

| Tecla | Efecto |
|---|---|
| `1`–`9` | Abre el módulo correspondiente. |
| `0` | Pide confirmación para salir. |
| `?` | Abre la ayuda de navegación. |
| `q` | Pide confirmación para salir. |

### 4.2 Listados de entidades

| Tecla | Efecto |
|---|---|
| `N` | Abre el formulario de alta. |
| `E` o `Enter` | Abre el formulario de edición del registro seleccionado. |
| `B` | Pide confirmación de baja lógica. |
| `/` | Pide un texto de búsqueda. |
| `C` | Limpia el filtro activo. |
| `T` | Alterna la inclusión de registros dados de baja (libros, estudiantes y empleados). |
| `O` | Alterna el orden del historial. |
| `M` | Cambia el modo de préstamos: activos → vencidos → todos. |
| `D` | Devuelve el préstamo activo seleccionado. |

### 4.3 Formularios

| Tecla | Efecto |
|---|---|
| Caracteres imprimibles | Se agregan al campo actual. |
| Retroceso | Elimina el último carácter. |
| Enter | Confirma el campo y avanza; en el último campo intenta guardar. |
| Tab | Acepta el valor actual y avanza sin guardar todavía. |
| Esc | Cancela todo el formulario sin guardar. |

Los campos con valor por defecto muestran `[valor]`; dejar el campo vacío y pulsar `Enter` conserva el valor por defecto. En los identificadores y fechas, un valor inválido muestra un mensaje y vuelve a pedir el campo.

### 4.4 Confirmaciones

| Entrada | Efecto |
|---|---|
| `s` o `S` seguido de `Enter` | Confirma la operación. |
| Cualquier otra respuesta o `Esc` | Cancela y conserva el estado anterior. |

La opción segura es siempre la de cancelar.

## 5. Reglas de navegación

1. **No hay rutas huérfanas:** toda pantalla abierta desde el menú vuelve a él con `Esc`.
2. **Los modales cancelan sin efectos:** `Esc` en un formulario no modifica el repositorio ni escribe JSON.
3. **La selección se conserva:** al volver de un formulario, el listado mantiene filtro y posición cuando el registro sigue existiendo; si desaparece, la selección se ajusta al último elemento válido.
4. **La paginación se recalcula:** el tamaño de página depende del alto de la consola; al redimensionar se vuelve a dibujar.
5. **El foco no sale de la pantalla:** las teclas de otros módulos se ignoran dentro de un formulario o confirmación.
6. **La salida es explícita:** desde el menú, `Esc`, `q` o `0` piden confirmación; desde una pantalla interna, `Esc` solo vuelve al menú.
7. **El estado del almacén es visible:** la barra inferior informa `ALMACEN OK`, `JOURNAL PENDIENTE` o `SOLO LECTURA` en todas las pantallas.
8. **La terminal mínima es 80×24:** por debajo se bloquea el dibujo y se pide ampliar la ventana.

## 6. Criterios de verificación

1. Cada fila de la tabla de transiciones se probó con teclado real.
2. Ninguna pantalla requiere más de dos pulsaciones para volver al menú.
3. Los atajos del pie coinciden con los implementados en `src/ui/pantallas.c` y `src/ui/tui.c`.
4. Los formularios aceptan `Esc` en cualquier campo y no dejan cambios parciales.
5. Las confirmaciones nunca ejecutan la acción destructiva por defecto.
6. La navegación funciona igual con UTF-8 y con modo ASCII.
