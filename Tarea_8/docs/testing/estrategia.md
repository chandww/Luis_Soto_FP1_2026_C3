# Estrategia de Validación y Pruebas

## 1. Objetivo

Verificar que el Sistema de Gestión de Biblioteca cumple los requisitos funcionales y no funcionales antes de declararlo terminado. La estrategia cubre el núcleo, la persistencia, la memoria dinámica, la interfaz TUI y la entrega, y exige evidencia reproducible para cada tarea marcada como completada en OpenSpec.

## 2. Niveles de prueba

| Nivel | Alcance | Herramienta | Criterio de aceptación |
|---|---|---|---|
| Unitario | Fechas, texto, validación, memoria, vectores, JSON | `tests/test_core.c` | Todos los casos pasan, sin fallos. |
| Integración | Alta de libro/estudiante/empleado, préstamo, devolución, historial y reinicio | `tests/test_core.c` con directorios temporales | El flujo completo persiste y la disponibilidad queda correcta. |
| Persistencia | JSON faltante, corrupto, BOM, respaldo, journal y replay | `tests/test_core.c` | Los datos válidos sobreviven; los corruptos se aíslan; no hay duplicados. |
| Memoria | Reserva, reasignación, liberación y vectores | Tracker de `memoria.c` | Cero bloques activos al finalizar la suite. |
| Interfaz | Arranque, menú, formularios, préstamo, devolución, reportes, configuración, respaldo y tamaño mínimo | Aplicación real + automatización de teclas | La aplicación responde, guarda y sale sin bloquearse. |
| Estático | Código C completo | GCC `-Wall -Wextra -Wpedantic` y Cppcheck | Sin errores ni advertencias del compilador; Cppcheck sin hallazgos de severidad alta. |
| Manual | Navegación, mensajes, estados vacíos, UTF-8 y ventana pequeña | Checklist de `docs/testing/resultados.md` | Cada recorrido produce el resultado esperado. |

## 3. Entorno de verificación

Verificación ejecutada en Windows 10/11 x64 con:

| Herramienta | Versión observada |
|---|---|
| Compilador | MinGW-W64 GCC 14.2.0 (UCRT, POSIX, SEH) |
| CMake | 3.31.5 |
| Ninja | 1.12.1 |
| GNU Make | 4.4.1 |
| Cppcheck | 2.16.0 |
| CTest | Incluido con CMake |

El proyecto es C11 estándar y no depende de una versión específica del compilador. Si el toolchain no está en `PATH`, se debe agregar su carpeta `bin` antes de configurar.

## 4. Organización de las pruebas

### 4.1 Suite automatizada del núcleo

El archivo `tests/test_core.c` contiene 239 afirmaciones agrupadas por área:

- **Fechas:** parseo, formato, comparación, suma/resta, años bisiestos y fechas imposibles.
- **Texto:** copia segura, recorte, comparación y búsqueda sin distinguir mayúsculas.
- **Validación:** campos obligatorios, longitudes, ISBN-10/13, correo, teléfono y rangos.
- **Memoria:** reserva, reasignación, vectores, desbordamiento, fallo de reasignación con conservación del bloque original y cero bloques activos.
- **JSON:** roundtrip de libros y lectura de archivos con BOM UTF-8.
- **Integración:** alta, modificación y baja de libro, estudiante y empleado; bloqueo de bajas con préstamos activos; préstamo; devolución; historial; reinicio; respaldo.
- **Circulación:** préstamos vencidos y días de retraso con fecha límite pasada, actual y futura.
- **Persistencia:** archivos faltantes, corrupción con cuarentena, restauración desde `.bak`, reparación de `siguiente_id`, recálculo de disponibilidad y detección de referencias inexistentes.
- **Configuración:** valores por defecto, actualización válida, rechazo de rangos inválidos y persistencia tras reinicio.

Cada prueba usa un directorio temporal propio y limpia sus archivos antes y después. La suite termina con una comprobación explícita de que `mem_bloques_activos()` es cero.

### 4.2 Pruebas de interfaz

La TUI se ejecuta como un proceso real en una consola nueva. La automatización activa la ventana con `WScript.Shell.AppActivate` y envía las mismas teclas que un usuario, ya sea con `SendKeys` o inyectando eventos `KEY_EVENT` en el buffer de entrada de la consola:

- Arranque con un directorio vacío y salida limpia.
- Alta de empleado, libro y estudiante con datos válidos.
- Préstamo de un ejemplar y devolución posterior.
- Reapertura con los datos persistidos.
- Apertura del panel, los listados, la configuración y el respaldo manual.
- Edición de la configuración y comprobación del valor persistido.
- Recorrido de los seis reportes con datos reales.
- Ejecución a 100×30 y a 70×20 (ventana menor al mínimo), fijando el tamaño exacto con la API de consola de Win32.
- Verificación de los JSON resultantes con `ConvertFrom-Json`.

Esta automatización no sustituye la revisión visual, pero prueba que la ruta de teclado, los formularios y la persistencia funcionan de extremo a extremo.

### 4.3 Pruebas de compilación y análisis estático

```powershell
# Configurar y compilar con CMake + Ninja
cmake --preset debug
cmake --build build/cmake

# Ejecutar CTest
ctest --test-dir build/cmake --output-on-failure

# Análisis estático
cppcheck --enable=warning,performance,portability --check-level=exhaustive `
  --std=c11 --inline-suppr --suppress=missingIncludeSystem --suppress=unusedFunction `
  -Isrc -Ithird_party/cJSON src
```

La compilación se considera aceptable solo si no hay errores y no hay advertencias de GCC. Cppcheck se considera aceptable sin mensajes `error`, `warning`, `performance` ni `portability`; los mensajes `information` sobre ramas limitadas no son hallazgos.

## 5. Criterios de aceptación por requisito

| Requisito | Evidencia mínima |
|---|---|
| Gestión de libros | Alta, consulta, búsqueda, modificación y baja lógica con ISBN único y validaciones. |
| Gestión de estudiantes | Alta, consulta, búsqueda, modificación y baja lógica con matrícula única. |
| Gestión de empleados | Alta, consulta, búsqueda, modificación y baja lógica con cédula única. |
| Préstamos | Disponibilidad, límites, fechas, referencias activas e historial. |
| Devoluciones | Estado, fecha, empleado, tardanza, reversión de disponibilidad e idempotencia. |
| Historial | Eventos append-only de alta, modificación, baja, préstamo y devolución. |
| Persistencia JSON | Creación, lectura, actualización, respaldo, journal y recuperación. |
| Memoria dinámica | Cero bloques activos y crecimiento de vectores sin fugas. |
| TUI | Diez opciones, formularios, tablas, mensajes y navegación por teclado. |
| Reportes | Inventario, categorías, activos, vencidos, rango y ranking. |
| Configuración | Valores por defecto, rangos, persistencia y respaldo manual. |

## 6. Datos de prueba

- ISBN válido usado en la integración: `9780306406157` (ISBN-13 con dígito verificador correcto).
- ISBN inválido de control: `9781234567890` (dígito verificador incorrecto).
- Fechas de control: `2024-02-29`, `2023-02-29`, `2025-04-31`, `2026-12-04`.
- Empleado de ejemplo: Ana Torres, cédula `001-1234567-8`.
- Estudiante de ejemplo: Luis Perez, matrícula `2024-0001`.
- Libro de ejemplo: *Cien Anios de Soledad*, 3 ejemplares.

Los datos de ejemplo del repositorio están en `data/` y se cargan con `--datos data`. Los archivos `journal.json`, `*.bak` y `backups/` son de ejecución y están excluidos por `.gitignore`.

## 7. Limitaciones conocidas

- **AddressSanitizer no está disponible** en el toolchain MinGW usado (`cannot find -lasan`). Se mitiga con el tracker interno de bloques, las comprobaciones de la suite y Cppcheck exhaustivo.
- **La automatización de teclas depende de una consola interactiva**; no se ejecuta en entornos sin escritorio. La suite del núcleo sí es completamente headless.
- **La revisión visual de colores y UTF-8** requiere una terminal real; los textos de la interfaz se mantienen en ASCII para que el modo de respaldo sea legible.
- **La ventana menor a 80×24** muestra el aviso y espera una tecla; para continuar hay que ampliar la ventana manualmente.

## 8. Registro de resultados

Los resultados reales, con fecha, comando, resultado esperado y resultado obtenido, se registran en `docs/testing/resultados.md`. No se marca una tarea de OpenSpec como completada sin una fila correspondiente en ese registro.
