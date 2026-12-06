# Resultados de Validación y Pruebas

## 1. Alcance

Este documento registra la verificación real del Sistema de Gestión de Biblioteca. Cada fila indica qué se probó, con qué datos, qué se esperaba y qué se obtuvo. Las fechas corresponden a la ejecución en el entorno de desarrollo.

- Sistema: Windows 11 x64.
- Compilador: MinGW-W64 GCC 14.2.0 (UCRT, POSIX, SEH).
- CMake 3.31.5, Ninja 1.12.1, GNU Make 4.4.1, Cppcheck 2.16.0.
- Build de depuración: `build/cmake/`.
- Build limpio de verificación: `build/verificacion/` (Release).
- Datos de ejemplo: `data/`.
- Datos de integración: `%TEMP%\biblioteca_final/`.

## 2. Resumen

| ID | Verificación | Resultado | Estado |
|---|---|---|---|
| R-01 | Compilación limpia en directorio nuevo | 28/28 objetivos, sin errores ni advertencias | Aprobado |
| R-02 | `ctest` sobre la suite del núcleo | 1/1 prueba aprobada | Aprobado |
| R-03 | Afirmaciones de la suite | 239 ejecutadas, 0 fallos | Aprobado |
| R-04 | Tracker de memoria al finalizar | 0 bloques activos | Aprobado |
| R-05 | Análisis estático con Cppcheck | Código de salida 0; sin error/warning/performance/portability | Aprobado |
| R-06 | Apertura de las diez pantallas TUI | Las nueve pantallas del menú más el menú abren y vuelven | Aprobado |
| R-07 | Carga de datos de ejemplo | Libro, estudiante, empleado, préstamo, historial y configuración visibles | Aprobado |
| R-08 | Flujo completo por TUI en directorio vacío | Alta de empleado, libro, estudiante, préstamo y devolución | Aprobado |
| R-09 | Persistencia tras reinicio | Datos y estados conservados; disponibilidad correcta | Aprobado |
| R-10 | Creación, lectura y actualización de JSON | Archivos creados, leídos, actualizados y respaldados | Aprobado |
| R-11 | Recuperación de JSON corrupto | Cuarentena y restauración desde `.bak` | Aprobado |
| R-12 | Lectura de JSON UTF-8 con BOM | Archivo aceptado y datos cargados | Aprobado |
| R-13 | Reparación de identificadores y disponibilidad | `siguiente_id` corregido y disponibilidad recalculada | Aprobado |
| R-14 | Referencias inexistentes | Almacén en solo lectura con advertencia visible | Aprobado |
| R-15 | Configuración persistente y validación de rangos | Valores guardados; valor inválido rechazado sin perder el anterior | Aprobado |
| R-16 | Ventana exacta de 100×30 | 30 líneas, ancho 100, módulo abierto y salida con código 0 | Aprobado |
| R-17 | Ventana exacta de 70×20 | Aviso de tamaño mínimo con `Tamano actual: 70x20` | Aprobado (comportamiento esperado) |
| R-18 | AddressSanitizer | No disponible en el toolchain (`cannot find -lasan`) | No aplicable |
| R-19 | Edición de configuración desde la TUI | Días cambiados de 7 a 10 y persistidos | Aprobado |
| R-20 | Respaldo manual desde la TUI | Carpeta `backups/respaldo-*` con los siete JSON | Aprobado |
| R-21 | Los seis reportes con datos reales | Inventario, categorías, activos, vencidos, historial y ranking | Aprobado |

## 3. Compilación y pruebas automatizadas

### R-01. Compilación limpia

Comando:

```powershell
$env:Path = 'C:\Program Files\CodeBlocks\MinGW\bin;' + $env:Path
cmake -S . -B build/verificacion -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/verificacion --clean-first
```

Resultado observado: configuración y generación correctas; 28 de 28 objetivos compilados; enlaces de `sistema_biblioteca.exe` y `test_core.exe`; sin `warning:` ni `error:`.

Durante la primera compilación Release se detectó una advertencia `-Wstringop-truncation` en `src/ui/pantallas.c` al construir una columna con `strncat`. Se sustituyó por una copia acotada con `memcpy` que respeta límites y secuencias UTF-8. La recompilación limpia posterior no produjo advertencias.

### R-02 y R-03. Suite del núcleo

Comando:

```powershell
ctest --test-dir build/verificacion --output-on-failure
```

Salida observada:

```text
1/1 Test #1: nucleo ...........................   Passed
100% tests passed, 0 tests failed out of 1
```

Ejecución directa:

```powershell
.\build\cmake\test_core.exe
```

Salida observada:

```text
== Pruebas del Sistema de Biblioteca ==
Pruebas ejecutadas: 239, fallos: 0
```

Áreas cubiertas:

- Fechas válidas e inválidas, años bisiestos, suma y diferencia de días.
- Copia, recorte, comparación y búsqueda de texto sin distinguir mayúsculas.
- ISBN-10, ISBN-13, correo y teléfono.
- Reserva, crecimiento, desbordamiento, fallo de reasignación y liberación de memoria.
- Roundtrip JSON de libros.
- Creación, lectura y actualización de `libros.json` en un directorio temporal.
- Alta de empleado, estudiante y libro; rechazo de ISBN duplicado.
- Modificación de libro, estudiante y empleado con persistencia del cambio.
- Baja de libro, estudiante y empleado bloqueada mientras exista un préstamo activo.
- Baja lógica de libro sin préstamos activos, exclusión de operativos y persistencia de la marca.
- Préstamo, descuento de disponibilidad, reinicio, devolución y restauración de disponibilidad.
- Cálculo de préstamos vencidos y días de retraso con límite pasado, actual y futuro.
- Rechazo de devolución duplicada y persistencia del estado `DEVUELTO`.
- Historial con al menos cinco eventos y respaldo manual.
- Recuperación de archivo corrupto desde `.bak` y cuarentena.
- Lectura de archivo con BOM UTF-8.
- Reparación de `siguiente_id` y recálculo de disponibilidad.
- Detección de préstamos con referencias inexistentes y paso a solo lectura.
- Configuración por defecto, actualización, rechazo de valores inválidos y persistencia tras reinicio.

### R-04. Memoria dinámica

La suite incluye un vector que crece hasta 100 elementos, comprueba el contenido, libera el vector y verifica que el número de bloques activos vuelve al valor inicial. También prueba:

- Rechazo de crecimiento cuando la capacidad desborda `size_t`.
- Fallo de `mem_reasignar` con un tamaño imposible.
- Conservación del contenido del bloque original después del fallo.
- Conservación del registro del bloque en el tracker.

Al finalizar todas las pruebas, `main` comprueba `mem_bloques_activos() == 0`; si no fuera así, imprime el informe de bloques y devuelve error. Resultado observado: **0 bloques activos**.

### R-05. Análisis estático

Comando:

```powershell
cppcheck --enable=warning,performance,portability --check-level=exhaustive `
  --std=c11 --inline-suppr --suppress=missingIncludeSystem --suppress=unusedFunction `
  -Isrc -Ithird_party/cJSON src
```

Resultado observado: 22/22 archivos revisados, código de salida 0, sin mensajes de error, advertencia, rendimiento o portabilidad. Solo aparecen mensajes informativos de ramas limitadas, que no son hallazgos.

## 4. Interfaz TUI

### R-06. Recorrido de las pantallas

Se ejecutó la aplicación con `--datos data` en una consola Win32 y se enviaron las teclas del menú. Para leer el contenido se usó una herramienta auxiliar que se adjunta a la consola y copia el buffer de texto.

| Pantalla | Ruta observada | Contenido esperado | Resultado |
|---|---|---|---|
| Menú | `Ruta: Inicio` | `Menu principal` | Visible |
| Panel | `Ruta: Inicio > Panel principal` | `Resumen general` | Visible |
| Libros | `Ruta: Inicio > Libros` | `Catalogo de libros`, *Cien Anios de Soledad* | Visible |
| Estudiantes | `Ruta: Inicio > Estudiantes` | `Gestion de estudiantes`, Luis Perez | Visible |
| Empleados | `Ruta: Inicio > Empleados` | `Gestion de empleados`, Ana Torres | Visible |
| Préstamos | `Ruta: Inicio > Prestamos` | `Gestion de prestamos`, estado `ACTIVO` | Visible |
| Devoluciones | `Ruta: Inicio > Devoluciones` | `Registrar devoluciones` | Visible |
| Historial | `Ruta: Inicio > Historial` | `Historial de movimientos`, evento `DEVOLUCION` | Visible |
| Reportes | `Ruta: Inicio > Reportes` | `Seleccione un reporte` | Visible |
| Configuración | `Ruta: Inicio > Configuracion` | `Dias de prestamo por defecto` | Visible |

La aplicación volvió al menú con `Esc` después de cada pantalla y terminó con código 0.

### R-16 y R-17. Tamaños de ventana

Para fijar el tamaño exacto se adjuntó un helper Win32 a la consola del proceso y se llamó a `SetConsoleWindowInfo` y `SetConsoleScreenBufferSize`. Después se inyectaron teclas en el buffer de entrada de la consola y se leyó el buffer de salida. Así se evita depender del tamaño por defecto de Windows Terminal.

| Tamaño | Secuencia | Resultado observado |
|---|---|---|
| 100×30 | Redimensionar, abrir **Libros**, volver y salir | Buffer de 30 líneas y ancho máximo 100; la pantalla de libros se dibujó completa; salida con código 0. |
| 70×20 | Redimensionar y enviar una tecla | Buffer de 20 líneas; mostró `La ventana es demasiado pequena`, `Amplie la consola a un minimo de 80x24` y `Tamano actual: 70x20`; no dibujó tablas y quedó esperando otra tecla. |

El mínimo documentado y aplicado es 80×24. La comprobación de 70×20 se cerró terminando el proceso de prueba después de capturar la pantalla.

### R-19. Edición de configuración desde la TUI

En una copia de `data/` se abrió **Configuración** con `9`, se pulsó `E`, se cambió «Días de préstamo» de 7 a 10 y se aceptaron los demás campos con `Enter`.

Resultado observado: la pantalla mostró `Dias de prestamo por defecto: 10` y el archivo `configuracion.json` conservó el valor. Un valor de días fuera de 1–365 se rechaza en la validación del núcleo y mantiene la configuración anterior (R-15).

### R-20. Respaldo manual desde la TUI

En la misma sesión se pulsó `R`. Resultado observado:

```text
Respaldo creado en: ...\backups\respaldo-20261205-002847
```

La carpeta creada contenía `libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `historial.json`, `configuracion.json` y `journal.json`, todos con contenido legible. El journal estaba en estado `LIMPIO`.

### R-21. Reportes con datos reales

Se abrió **Reportes** con `8` y se recorrieron las seis opciones con los datos de `data/`:

| Reporte | Resultado observado |
|---|---|
| Inventario y disponibilidad | 1 libro activo; *Cien Anios de Soledad*, total 3, disponible 2. |
| Disponibilidad por categoría | Categoría `Novela`: 1 libro, 3 ejemplares, 2 disponibles. |
| Préstamos activos | Préstamo 2, libro 1, Luis Perez, del 2026-12-04 al 2026-12-11, estado `ACTIVO`. |
| Préstamos vencidos | 0 registros y mensaje `No hay prestamos vencidos: no existen retrasos.` |
| Historial por rango de fechas | 6 eventos; resumen con 3 altas, 0 modificaciones, 0 bajas, 2 préstamos y 1 devolución. |
| Libros más prestados | Puesto 1, libro 1, *Cien Anios de Soledad*, 2 préstamos históricos. |

El resumen largo del reporte de historial se recorta al ancho de la consola para no invadir la cabecera de la tabla; se corrigió tras detectar el desbordamiento en la primera captura a 100 columnas.

### R-18. AddressSanitizer

El toolchain MinGW usado no incluye la biblioteca `libasan`; al intentar enlazar con `-fsanitize=address` el enlazador responde `cannot find -lasan`. Por eso no se ejecutó ASan. La cobertura de memoria se cubre con el tracker interno, las pruebas de crecimiento y liberación, y Cppcheck.

## 5. Persistencia JSON

### R-10. Creación, lectura y actualización

En un directorio vacío se ejecutó el flujo completo por TUI. Al finalizar, el directorio contenía:

```text
configuracion.json
empleados.json
empleados.json.bak
estudiantes.json
estudiantes.json.bak
historial.json
historial.json.bak
journal.json
journal.json.bak
libros.json
libros.json.bak
prestamos.json
prestamos.json.bak
```

Comprobaciones con `ConvertFrom-Json`:

```text
libros=1 disp=3/3
prestamos=1 estado=DEVUELTO fecha_dev=2026-12-05
estudiantes=1 empleados=1 eventos=5
```

Interpretación:

- Los archivos se crearon desde cero al registrar las entidades.
- Se leyeron correctamente al reiniciar la aplicación.
- Se actualizaron al prestar y devolver.
- La disponibilidad pasó de `3/3` a `2/3` al prestar y volvió a `3/3` al devolver.
- El préstamo quedó en estado `DEVUELTO` con fecha real de devolución.
- El historial contiene cinco eventos: tres altas, un préstamo y una devolución.
- Los archivos `.bak` conservan la versión anterior de cada colección.

### R-11. Recuperación de archivo corrupto

Prueba automatizada: se creó un libro, se copió `libros.json` a `libros.json.bak`, se reemplazó el archivo principal por `{ esto no es json` y se reinició la aplicación.

Resultado observado:

- El arranque fue exitoso.
- El libro se restauró desde `.bak` y el catálogo mostró 1 registro.
- El archivo corrupto se movió a `libros.json.corrupto-AAAAMMDD-HHMMSS`.
- El almacén quedó operativo, no en solo lectura.

### R-12. Archivo con BOM

Se escribió `libros.json` con la marca UTF-8 `EF BB BF` al inicio y se reinició la aplicación. Resultado: el archivo se aceptó y el libro se cargó correctamente.

### R-13. Reparación de identificadores y disponibilidad

Se alteró el JSON para dejar `siguiente_id = 1` y `cantidad_disponible = 99` en un libro de 2 ejemplares. Al cargar:

- La disponibilidad se recalculó a `2/2`, igual al total porque no había préstamos activos.
- Al registrar un segundo libro, recibió el ID 2, demostrando que `siguiente_id` se corrigió.

### R-14. Referencias inexistentes

Se escribió un préstamo activo con `libro_id`, `estudiante_id` y `empleado_prestamo_id` iguales a 999. Al cargar:

- El préstamo se cargó para diagnóstico.
- El almacén pasó a `SOLO LECTURA`.
- La advertencia del sistema mencionó las referencias inexistentes.

### R-15. Configuración

Prueba automatizada:

1. Se verificaron los valores por defecto: 7 días y máximo 3.
2. Se cambió a 14 días, máximo 5, tema `oscuro`, modo de caracteres `no` y respaldo automático `si`.
3. Se rechazó un valor de 0 días y se conservó el valor anterior de 14.
4. Se reinició la aplicación y se comprobaron los valores persistidos.

Resultado observado: todos los cambios válidos persistieron y el valor inválido no alteró la configuración.

## 6. Demostración final

Secuencia ejecutada en `%TEMP%\biblioteca_final` con el ejecutable de `build/cmake`:

1. Alta de empleado: Ana Torres, cédula `001-1234567-8`.
2. Alta de libro: *Cien Anios de Soledad*, ISBN `9780306406157`, 3 ejemplares.
3. Alta de estudiante: Luis Perez, matrícula `2024-0001`.
4. Préstamo del libro 1 al estudiante 1 con el empleado 1.
5. Devolución con fecha real y empleado 1.
6. Apertura del reporte de inventario y del historial.
7. Salida con confirmación.
8. Reapertura con el mismo directorio de datos.

Resultado: la aplicación terminó con código 0; al reabrir, el catálogo mostró el libro y el historial mostró los eventos. La disponibilidad final fue `3/3` y el préstamo quedó `DEVUELTO`.

## 7. Limitaciones y observaciones

- **ASan no disponible:** el toolchain no incluye `libasan`; ver R-18.
- **Revisión visual de color:** la comprobación de la TUI se hizo sobre el texto del buffer de consola. La paleta y el contraste deben revisarse visualmente en la terminal de destino; los textos se mantienen en ASCII para que el modo de respaldo sea legible.
- **Tema y modo de caracteres:** se persisten y se muestran en configuración, pero la paleta de la TUI y la salida UTF-8 son fijas en esta versión.
- **Ventana pequeña:** por debajo de 80×24 la aplicación no dibuja tablas y espera a que se amplíe la ventana; esto es intencional.
- **Journal:** el journal se crea al iniciar y permanece en disco. Su estado normal es `LIMPIO`; si una operación queda pendiente, el siguiente arranque intenta reproducirla.

## 8. Conclusión

El sistema compila sin advertencias en un directorio nuevo, supera 239 afirmaciones automatizadas sin fallos, no deja bloques de memoria activos, pasa el análisis estático, abre y navega las diez pantallas de la TUI, crea y actualiza los archivos JSON, recupera datos corruptos desde respaldo y conserva la información tras reiniciar. Los seis requisitos oficiales quedan cubiertos con evidencia reproducible.
