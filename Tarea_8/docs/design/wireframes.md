# Bocetos de Pantallas de la TUI

## 1. Propósito y alcance

Este documento describe la interfaz de terminal del Sistema de Gestión de Biblioteca: distribución, componentes, estados vacíos, errores y atajos de cada pantalla. Los dibujos vectoriales imprimibles están en `docs/design/*.svg`. La implementación correspondiente vive en `src/ui/`.

La TUI usa una consola Win32 en UTF-8 con secuencias ANSI cuando están disponibles y un modo ASCII de respaldo. No requiere ratón ni bibliotecas de terceros: toda la interacción es por teclado.

## 2. Marco común

Todas las pantallas comparten el mismo marco, calculado a partir del tamaño real de la consola:

```text
fila 0   SISTEMA DE BIBLIOTECA                         Responsable: <nombre>
fila 1   Ruta: Inicio > ...                                         AAAA-MM-DD HH:MM
fila 2   ────────────────────────────────────────────────────────────────────────
fila 3   <título de la pantalla>
fila 4   ────────────────────────────────────────────────────────────────────────
fila 5   <resumen, filtro y paginación>
...
         <contenido: tablas, formularios o menús>
...
fila A-3 <mensaje de éxito, error, aviso o confirmación>
fila A-2 ────────────────────────────────────────────────────────────────────────
fila A-1 <atajos de teclado>                                    ALMACEN OK
```

- `A` es el alto de la consola. El mínimo soportado es **80×24**.
- Si la ventana es menor, se muestra una pantalla de aviso y se espera una tecla para reintentar.
- La barra de estado inferior muestra `ALMACEN OK`, `JOURNAL PENDIENTE` o `SOLO LECTURA`.
- Los mensajes destructivos usan confirmación con opción segura por defecto (`s/N`).
- Los textos largos se recortan con `...` respetando caracteres UTF-8.
- La selección se marca con `> ` y color destacado.

### 2.1 Paleta

| Uso | Color |
|---|---|
| Texto normal | gris claro |
| Títulos y encabezados | azul/cian |
| Selección y éxito | verde |
| Avisos | ámbar |
| Errores y solo lectura | rojo |
| Texto secundario | gris tenue |

### 2.2 Componentes

- **Encabezado:** ruta de navegación, título, responsable y marca de tiempo.
- **Barra de resumen:** filtro activo, número de registros y página actual.
- **Tabla:** cabecera fija en la fila 6 y filas de datos desde la fila 8.
- **Pie:** atajos contextuales y estado del almacén.
- **Mensaje:** una sola línea en `alto-3`; se limpia antes de escribir.
- **Formulario:** etiqueta y valor en la misma línea; `Enter` avanza, `Esc` cancela.
- **Confirmación:** pregunta en `alto-3` con `(s/N)`; solo `s` o `S` confirma.

## 3. Inventario de pantallas

| Opción | Pantalla | Archivo de diseño |
|---|---|---|
| 1 | Panel principal (dashboard) | `dashboard.svg` |
| 2 | Gestión de libros | `gestion-libros.svg` |
| 3 | Gestión de estudiantes | `gestion-estudiantes.svg` |
| 4 | Gestión de empleados | `gestion-empleados.svg` |
| 5 | Gestión de préstamos | `gestion-prestamos.svg` |
| 6 | Gestión de devoluciones | `gestion-devoluciones.svg` |
| 7 | Historial de movimientos | `historial.svg` |
| 8 | Reportes | `reportes.svg` |
| 9 | Configuración | `configuracion.svg` |
| 0 | Salir del sistema | `menu-principal.svg` |

## 4. Menú principal

```text
MENU PRINCIPAL

  ┌ Modulos ──────────────────────────────┐   Resumen rapido
  │  [1] Panel principal                  │   ─────────────────────
  │  [2] Libros                           │   Libros activos:      1
  │  [3] Estudiantes                      │   Estudiantes:         1
  │  [4] Empleados                        │   Empleados:           1
  │  [5] Prestamos                        │   Prestamos activos:   1
  │  [6] Devoluciones                     │   Prestamos vencidos:  0
  │  [7] Historial de movimientos         │   Responsable actual: Ana Torres
  │  [8] Reportes                         │
  │  [9] Configuracion                    │
  │  [0] Salir del sistema                │
  └───────────────────────────────────────┘

Flechas: mover  Enter: abrir  1-9/0: acceso directo  ?: ayuda  Esc: salir
```

- **Estado vacío:** los contadores muestran `0`; el panel invita a registrar datos.
- **Ayuda (`?`):** pantalla de referencia con teclas generales, atajos de listados y nota de persistencia.
- **Salida:** `0`, `Esc` o la opción final piden confirmación; si el almacén está en solo lectura se añade una segunda confirmación.

## 5. Panel principal

```text
Inicio > Panel principal
Panel principal
────────────────────────────────────────────────────────────
Resumen general
────────────────────────────────────────────────────────────
Libros activos:            1
Ejemplares totales:        3
Ejemplares disponibles:    2
Estudiantes activos:       1
Empleados activos:         1
Prestamos activos:         1
Prestamos vencidos:        0

Sin prestamos vencidos.
```

- **Con vencidos:** la línea de vencidos se muestra en rojo y aparece `ALERTA: N prestamo(s) vencido(s). Pulse V para verlos.`
- **Estado vacío:** si no hay libros ni estudiantes, se muestra `Comience registrando libros, estudiantes y empleados.`
- **Advertencia del almacén:** si existe, se muestra bajo el resumen en color ámbar.
- **Atajos:** `V` abre vencidos, `L` libros, `E` estudiantes, `P` préstamos, `Esc`/`Enter` vuelven al menú.

## 6. Gestión de libros

```text
Inicio > Libros
Catalogo de libros
Filtro: (todos)  |  Registros: 1  |  Pagina 1/1
──────────────────────────────────────────────────────────────────────────────
ID   ISBN            TITULO                              AUTOR                    CATEGORIA        DISP.
──────────────────────────────────────────────────────────────────────────────
> 1  9780306406157   Cien Anios de Soledad              Gabriel Garcia Marquez   Novela           2/3
```

- **Columnas:** ID, ISBN, título, autor, categoría y disponibilidad `disponible/total`.
- **Bajas:** se marcan con ` BAJA` cuando el filtro `T` incluye registros dados de baja.
- **Búsqueda (`/`):** por título, autor, ISBN, editorial o categoría; `C` limpia el filtro.
- **Formulario:** ISBN, título, autor, editorial, año, categoría y cantidad total. Los campos con `*` son obligatorios.
- **Validaciones visibles:** ISBN-10/13 con dígito verificador, año entre 1000 y 2100, cantidad entre 1 y 100000, ISBN único.
- **Baja (`B`):** confirmación; se rechaza con préstamos activos y conserva historial.
- **Estado vacío:** `No hay libros que coincidan. Pulse N para registrar uno.`
- **Atajos:** flechas, `Enter`/`E` editar, `N` nuevo, `B` baja, `/` buscar, `C` limpiar, `T` incluir bajas, `Esc` volver.

## 7. Gestión de estudiantes

```text
Inicio > Estudiantes
Gestion de estudiantes
Filtro: (todos)  |  Registros: 1  |  Pagina 1/1
──────────────────────────────────────────────────────────────────────────────
ID   MATRICULA       NOMBRE                                  CARRERA                  TELEFONO
──────────────────────────────────────────────────────────────────────────────
> 1  2024-0001       Luis Perez                              Ingenieria de Software   8095559876
```

- **Búsqueda:** nombre, matrícula, carrera o correo.
- **Formulario:** matrícula, nombre completo, carrera, correo y teléfono; todos obligatorios.
- **Validaciones:** matrícula única, correo con una sola `@` y dominio válido, teléfono con formato permitido.
- **Baja lógica:** se rechaza si el estudiante tiene préstamos activos; conserva historial.
- **Estado vacío:** `No hay estudiantes que coincidan. Pulse N para registrar uno.`
- **Atajos:** los mismos que en libros.

## 8. Gestión de empleados

```text
Inicio > Empleados
Gestion de empleados
Filtro: (todos)  |  Registros: 1  |  Pagina 1/1
──────────────────────────────────────────────────────────────────────────────
ID   CEDULA          NOMBRE                                  CARGO                    TELEFONO
──────────────────────────────────────────────────────────────────────────────
> 1  001-1234567-8   Ana Torres                              Bibliotecaria            8095551234
```

- **Búsqueda:** nombre, cédula, cargo o correo.
- **Formulario:** nombre completo, cédula, cargo, correo y teléfono; todos obligatorios.
- **Validaciones:** cédula única y formato de correo/teléfono.
- **Baja lógica:** se rechaza si el empleado participa en operaciones activas o referencias obligatorias.
- **Estado vacío:** `No hay empleados que coincidan. Pulse N para registrar uno.`
- **Atajos:** los mismos que en libros.

## 9. Gestión de préstamos

```text
Inicio > Prestamos
Gestion de prestamos
Filtro: (todos)  |  Registros: 2  |  Pagina 1/1  [ACTIVOS]
──────────────────────────────────────────────────────────────────────────────
ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      ESTADO
──────────────────────────────────────────────────────────────────────────────
> 2  Cien Anios de Soledad          Luis Perez                 2026-12-04 2026-12-11  ACTIVO
```

- **Modos (`M`):** activos, vencidos y todos. El modo vencido muestra la columna de días de retraso.
- **Búsqueda (`/`):** por título del libro o nombre del estudiante.
- **Alta (`N`):** asistente que muestra libros disponibles y estudiantes activos, y pide libro, estudiante, empleado, fecha de préstamo y fecha límite.
- **Detalle (`Enter`):** muestra libro, estudiante, responsables, fechas, estado, tardanza y días de retraso.
- **Devolución (`D`):** abre el flujo de devolución del préstamo activo seleccionado.
- **Validaciones:** referencias activas, disponibilidad, fechas coherentes, límite por estudiante y no duplicar el mismo libro activo para el mismo estudiante.
- **Estado vacío:** `No hay prestamos para el filtro actual. Pulse N para registrar uno.`
- **Atajos:** flechas, `N` nuevo, `D` devolver, `Enter` detalle, `M` modo, `/` buscar, `C` limpiar, `Esc` volver.

## 10. Gestión de devoluciones

```text
Inicio > Devoluciones
Registrar devoluciones
Filtro: (todos)  |  Registros: 1  |  Pagina 1/1  [prestamos activos]
──────────────────────────────────────────────────────────────────────────────
ID   LIBRO                          ESTUDIANTE                 PRESTAMO   LIMITE      RETRASO
──────────────────────────────────────────────────────────────────────────────
> 2  Cien Anios de Soledad          Luis Perez                 2026-12-04 2026-12-11  0 dia(s)
```

- Solo lista préstamos activos; los vencidos muestran días de retraso en ámbar.
- **Confirmación:** muestra los datos del préstamo, pide la fecha real de devolución y el empleado que recibe.
- **Resultado:** incrementa la disponibilidad, marca el préstamo como devuelto, registra tardanza e historial.
- **Errores:** préstamo inexistente, ya devuelto, fecha inválida, fecha anterior al préstamo o empleado inválido.
- **Estado vacío:** `No hay prestamos activos pendientes de devolucion.`
- **Atajos:** flechas, `Enter`/`D` devolver, `/` buscar, `C` limpiar, `Esc` volver.

## 11. Historial de movimientos

```text
Inicio > Historial
Historial de movimientos
Filtro: (todos)  |  Registros: 5  |  Pagina 1/1  [recientes primero]
──────────────────────────────────────────────────────────────────────────────
ID    FECHA/HORA         TIPO           ENTIDAD       DESCRIPCION
──────────────────────────────────────────────────────────────────────────────
> 5   2026-12-04 10:38   DEVOLUCION     PRESTAMO      Devolucion del prestamo 1
  4   2026-12-04 10:37   PRESTAMO       PRESTAMO      Prestamo del libro 1 al estudiante 1
  3   2026-12-04 10:37   ALTA           ESTUDIANTE    Alta de estudiante: Luis Perez
```

- **Orden (`O`):** alterna recientes primero / antiguos primero.
- **Búsqueda (`/`):** por descripción, tipo o entidad.
- **Estado vacío:** `No hay movimientos que coincidan con el filtro.`
- **Atajos:** flechas, `O` orden, `/` buscar, `C` limpiar, `Esc` volver.

## 12. Reportes

```text
Inicio > Reportes
Reportes
Seleccione un reporte:
> Inventario y disponibilidad
  Disponibilidad por categoria
  Prestamos activos
  Prestamos vencidos
  Historial por rango de fechas
  Libros mas prestados
  Volver al menu principal
```

- **Acceso directo:** teclas `1` a `6`.
- **Inventario:** ID, ISBN, título, categoría, total y disponibles de libros activos.
- **Categorías:** agrupación ordenada con número de libros, ejemplares y disponibles.
- **Préstamos activos/vencidos:** tablas con libro, estudiante, fechas y retraso.
- **Historial por rango:** pide fecha inicial y final; resume altas, modificaciones, bajas, préstamos y devoluciones.
- **Libros más prestados:** ranking por número histórico de préstamos.
- **Estados vacíos:** cada reporte tiene un mensaje propio, por ejemplo `No hay prestamos vencidos: no existen retrasos.`
- **Atajos:** flechas, `Enter` abrir, `1-6` acceso directo, `Esc` volver.

## 13. Configuración

```text
Inicio > Configuracion
Configuracion del sistema
────────────────────────────────────────────────────────────
Parametros actuales
────────────────────────────────────────────────────────────
Dias de prestamo por defecto:        7
Maximo de prestamos por estudiante:  3
Tema:                                claro
Modo de caracteres:                  auto
Respaldo automatico:                 no

Almacenamiento
────────────────────────────────────────────────────────────
Ruta de datos: C:\...\data
Estado del journal: LIMPIO
```

- **Edición (`E`):** días de préstamo (1–365), máximo de préstamos (1–50), tema, modo de caracteres y respaldo automático.
- **Respaldo manual (`R`):** crea una carpeta `backups/respaldo-AAAAMMDD-HHMMSS` con los JSON; muestra la ruta o el error.
- **Solo lectura:** se muestra en rojo y se rechaza cualquier cambio.
- **Advertencia del almacén:** se muestra en ámbar bajo el estado.
- **Atajos:** `E` editar, `R` respaldar, `Esc` volver.

## 14. Estados transversales

| Estado | Comportamiento |
|---|---|
| Ventana menor a 80×24 | Aviso centrado, sin dibujar tablas; espera tecla para reintentar. |
| Almacén en solo lectura | Barra `SOLO LECTURA`; las mutaciones fallan con error y no se guarda. |
| Journal pendiente | Barra `JOURNAL PENDIENTE`; el arranque intenta replay antes de habilitar la UI. |
| Error de validación | Mensaje rojo en `alto-3`, formulario conserva los valores y permite corregir. |
| Operación exitosa | Mensaje verde en `alto-3`; `ui_esperar` pide una tecla antes de redibujar. |
| Confirmación destructiva | `(s/N)`; cualquier respuesta distinta de `s`/`S` cancela. |
| Escape | Cancela la captura actual o vuelve a la pantalla anterior; en el menú pide salir. |

## 15. Criterios de verificación

1. Las diez opciones del menú tienen pantalla, ruta de entrada y ruta de salida.
2. Cada listado tiene estado vacío, filtro, paginación y acciones visibles en el pie.
3. Cada formulario marca campos obligatorios y permite cancelar con `Esc` sin guardar.
4. Toda operación destructiva pide confirmación con opción segura por defecto.
5. La interfaz funciona a 80×24 y en tamaños mayores, con UTF-8 y con modo ASCII.
6. Los mensajes de error y éxito no se superponen con la barra de estado.
7. Los bocetos SVG abren en un navegador sin dependencias externas ni imágenes incrustadas.
