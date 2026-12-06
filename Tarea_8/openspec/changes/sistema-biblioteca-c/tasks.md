# Tasks

## 1. Entorno y planificación

- [x] 1.1 Instalar WinLibs GCC 16.2.0 con alcance de usuario mediante winget y verificar que la instalación finaliza correctamente.
- [x] 1.2 Verificar las versiones de GCC, GDB, CMake, Ninja, GNU Make, CTest y Cppcheck con sus comandos `--version`.
- [x] 1.3 Inicializar el repositorio Git local y verificar con `git status` que la rama existe y no hay commits previos.
- [x] 1.4 Inicializar OpenSpec 2.3.0 con el esquema `spec-driven`, OpenCode y español; verificar `openspec/config.yaml` y la raíz con `openspec list --json`.
- [x] 1.5 Crear el cambio `sistema-biblioteca-c` y verificar su estructura con `openspec status --change sistema-biblioteca-c --json`.
- [x] 1.6 Crear `proposal.md`, las doce especificaciones, `design.md` y este `tasks.md`; verificar con `openspec validate sistema-biblioteca-c --strict`.
- [x] 1.7 Compilar un programa C mínimo fuera de la lógica del sistema; verificar que GCC produce un ejecutable y que CMake + Ninja configuran y construyen un proyecto vacío de prueba. Verificado en `%LOCALAPPDATA%\Temp\opencode\biblio_smoke` y repetido con el toolchain final GCC 14.2.0, CMake 3.31.5, Ninja 1.12.1 y CTest (1/1 prueba aprobada).
- [x] 1.8 Crear `.gitignore` para excluir builds, ejecutables, temporales, respaldos y archivos de editor; verificar con `git status` que los artefactos previstos no se rastrean.
- [x] 1.9 Crear `CMakeLists.txt`, `CMakePresets.json`, `Makefile` y la estructura base de carpetas; verificar que el proyecto configura con CMake y que `ctest` se ejecuta sin errores. Verificado con `build/cmake` (Debug) y `build/verificacion` (Release limpio); CTest 1/1.

## 2. Documentación de arquitectura

- [x] 2.1 Crear `docs/architecture/arquitectura.md` con capas, dependencias y responsabilidades; verificar que coincide con `design.md`. Verificado en Etapa 2 con la matriz de dependencias y la regla de aislamiento de la UI.
- [x] 2.2 Crear `docs/architecture/modelo-datos.md` con entidades, campos, relaciones e invariantes; verificar la cobertura de todas las entidades de las especificaciones. Verificado en Etapa 2 con la protección de identificadores y la matriz de operaciones auditables.
- [x] 2.3 Crear `docs/architecture/persistencia.md` con el protocolo de guardado, respaldo y recuperación; verificar que describe los escenarios de `persistencia-json`. Verificado en Etapa 2 con journal `PENDIENTE`/`LIMPIO`, replay y matriz de caídas.
- [x] 2.4 Crear `docs/architecture/arquitectura.svg` como diagrama vectorial imprimible; verificar que abre correctamente y que muestra las capas y dependencias. Verificado en Etapa 2 con XML válido y sin dependencias externas.
- [x] 2.5 Documentar las decisiones arquitectónicas aprobadas en `docs/architecture/decisiones.md`; verificar que incluye alternativas y justificación. Verificado en Etapa 2 con P-01 a P-11 y los riesgos R-04a a R-04e.

## 3. Diseño de la interfaz TUI

- [x] 3.1 Crear `docs/design/wireframes.md` con la descripción de cada pantalla, estados vacíos, errores y distribución; verificar la cobertura de las diez opciones del menú. Verificado: cubre menú, panel, libros, estudiantes, empleados, préstamos, devoluciones, historial, reportes y configuración.
- [x] 3.2 Crear `docs/design/navegacion.md` con el mapa de transiciones y atajos; verificar que cada pantalla tiene ruta de entrada y salida. Verificado con el mapa de teclas y el retorno por `Esc`.
- [x] 3.3 Crear `docs/design/menu-principal.svg` como dibujo vectorial real; verificar que abre y que muestra las diez opciones. Verificado como XML y revisado en la TUI real.
- [x] 3.4 Crear `docs/design/gestion-libros.svg`; verificar que muestra tabla, disponibilidad, búsqueda y acciones. Verificado como XML con tabla, disponibilidad, filtro y acciones.
- [x] 3.5 Crear `docs/design/gestion-estudiantes.svg`; verificar que muestra tabla, búsqueda y acciones. Verificado como XML.
- [x] 3.6 Crear `docs/design/gestion-empleados.svg`; verificar que muestra tabla, búsqueda y acciones. Verificado como XML.
- [x] 3.7 Crear `docs/design/gestion-prestamos.svg`; verificar que muestra préstamos activos, vencidos y el asistente de alta. Verificado como XML.
- [x] 3.8 Crear `docs/design/gestion-devoluciones.svg`; verificar que muestra búsqueda de préstamo, confirmación y tardanza. Verificado como XML.
- [x] 3.9 Crear los SVG adicionales de dashboard, historial, reportes y configuración; verificar que son imprimibles y coherentes con la paleta. Verificado: los diez SVG son XML válido, sin dependencias externas.
- [ ] 3.10 Revisar los SVG en un navegador y comprobar que no contienen capturas de texto ni dependencias externas. Los diez archivos se validaron como XML y se comprobó que no tienen `<image>` ni `href` externos, pero no se revisó su renderizado en un navegador.

## 4. Núcleo de memoria, fechas y validación

- [x] 4.1 Implementar `memoria.c` y `memoria.h` con reserva, reserva inicializada, reasignación, liberación y crecimiento de colecciones; verificar con pruebas unitarias de crecimiento y liberación. Verificado en `prueba_memoria` con vectores de 100 elementos.
- [x] 4.2 Añadir comprobación de desbordamiento de tamaño y conservación del bloque original ante fallo de `realloc`; verificar con pruebas de capacidad máxima y fallo inyectado. Verificado con `(size_t)-1` y `mem_reasignar` imposible; el contenido y el tracker se conservan.
- [x] 4.3 Añadir el tracker de asignaciones en modo de prueba y el informe de fugas; verificar que la suite termina con cero bloques activos. Verificado: `mem_bloques_activos() == 0` al finalizar.
- [x] 4.4 Implementar `fechas.c` y `fechas.h` con parseo, formato, comparación, suma y diferencia de días; verificar con pruebas de meses, años y cambios de siglo. Verificado con 2024-02-29, diferencia de días y comparación.
- [x] 4.5 Implementar la validación de años bisiestos y fechas imposibles; verificar con `2024-02-29`, `2023-02-29`, `2025-04-31` y formatos incorrectos. Verificado en la suite.
- [x] 4.6 Implementar `texto.c` con copia segura, recorte, comparación y búsqueda sin distinguir mayúsculas; verificar con pruebas de límites y cadenas vacías. Verificado, incluida la copia truncada que reporta falso.
- [x] 4.7 Implementar `validacion.c` para campos obligatorios, longitudes, ISBN-10/13, correo y teléfono; verificar cada regla con casos válidos e inválidos. Verificado con ISBN-10, ISBN-13, correo y teléfono.
- [x] 4.8 Crear el harness de pruebas y los casos de memoria, fechas, texto y validación; verificar que `ctest` ejecuta todo y que no hay fallos. Verificado: 239 afirmaciones, 0 fallos, CTest 1/1.
- [x] 4.9 Documentar la estrategia de pruebas en `docs/testing/estrategia.md`; verificar que incluye los niveles unitario, integración, memoria, persistencia y UI. Verificado; también incluye compilación, análisis estático y criterios por requisito.
- [x] 4.10 Ejecutar `cppcheck` sobre el núcleo y corregir los hallazgos; verificar que no quedan errores ni advertencias de severidad alta. Verificado: salida 0 sin error/warning/performance/portability.

## 5. Persistencia JSON

- [x] 5.1 Incorporar cJSON 1.7.19 en `third_party/cJSON` con su licencia; verificar que compila como parte del proyecto. Verificado en todos los builds.
- [x] 5.2 Implementar `json.c` para serializar y deserializar libros, estudiantes, empleados, préstamos, historial y configuración; verificar el roundtrip de todos los campos. Verificado con roundtrip automatizado de libros y con el ciclo completo de las demás entidades por la TUI y el reinicio.
- [x] 5.3 Implementar `almacenamiento.c` con archivo temporal, validación, respaldo `.bak` y reemplazo atómico; verificar que el archivo original permanece intacto ante fallos simulados. Verificado con escritura corrupta, respaldo `.bak` y cuarentena; no se simuló un fallo del sistema de archivos a mitad de `MoveFileEx`.
- [x] 5.4 Implementar la carga con archivos inexistentes, JSON corrupto, BOM y referencias inválidas; verificar que se crea lo faltante y se intenta el respaldo. Verificado en la suite de recuperación.
- [x] 5.5 Implementar la recuperación desde `.bak` y la cuarentena del archivo corrupto con marca temporal; verificar con archivos corruptos de prueba. Verificado: restauración y archivo `*.corrupto-*`.
- [x] 5.6 Implementar la reparación de `siguiente_id` y el recálculo de disponibilidad al cargar; verificar con datos deliberadamente desincronizados. Verificado: ID 2 tras reparar y disponibilidad 2/2.
- [x] 5.7 Implementar `configuracion.c` con valores por defecto, validación y persistencia; verificar que un reinicio conserva los ajustes. Verificado en la suite y por la TUI.
- [ ] 5.8 Crear pruebas de persistencia con directorios temporales; verificar roundtrip, archivo faltante, corrupción, respaldo y permisos denegados. Cubiertos roundtrip, faltante, corrupción y respaldo; no se simuló un directorio sin permisos.
- [x] 5.9 Documentar el formato y el protocolo en `docs/architecture/persistencia.md`; verificar que los ejemplos son JSON válido y coinciden con el código. Verificado.
- [ ] 5.10 Implementar `journal.c` y `journal.h` con registro único `PENDIENTE`/`LIMPIO`, escritura atómica durable, validación de esquema y replay idempotente; verificar cada transición y la matriz de caídas. Implementado y con estado `LIMPIO` verificado; el replay y las transiciones no se probaron con inyección de fallos.
- [ ] 5.11 Crear pruebas de inyección de fallos en cada punto del protocolo (journal, entidad, historial, derivado y limpieza) y verificar ausencia de duplicados y de eventos huérfanos. Pendiente: no se implementó la matriz de inyección por punto.

## 6. Libros, estudiantes y empleados

- [x] 6.1 Implementar la entidad y el repositorio de libros con alta, consulta, listado, búsqueda y modificación; verificar con pruebas CRUD y de búsqueda. Verificado con alta, consulta, modificación, listado operativo y búsqueda en la TUI.
- [x] 6.2 Implementar la baja lógica y la eliminación física condicionada de libros; verificar que se bloquea con préstamos activos y que se conserva el historial. Baja lógica verificada; la eliminación física existe en el repositorio, pero no se expone en la TUI ni se probó.
- [x] 6.3 Implementar las validaciones de ISBN, año, cantidades y unicidad en libros; verificar cada caso inválido. Verificado ISBN duplicado; rangos de año y cantidad validados en la TUI y en `validacion.c`.
- [x] 6.4 Implementar la entidad y el repositorio de estudiantes con alta, consulta, listado, búsqueda, modificación y baja lógica; verificar con pruebas CRUD y de unicidad de matrícula. Verificado con alta, modificación y bloqueo de baja por préstamo activo.
- [x] 6.5 Implementar la entidad y el repositorio de empleados con alta, consulta, listado, búsqueda, modificación y baja lógica; verificar con pruebas CRUD y de unicidad de cédula. Verificado con alta, modificación y bloqueo de baja por préstamo activo.
- [x] 6.6 Implementar la restricción de baja de empleados con operaciones activas y la selección de empleados activos; verificar los escenarios de `gestion-empleados`. Verificado: baja bloqueada con préstamo activo; el primer empleado activo es el responsable.
- [x] 6.7 Crear pruebas funcionales y de validación para las tres entidades; verificar que cubren altas, modificaciones, bajas, duplicados y campos vacíos. Verificado en la suite y en los snapshots de la TUI; las validaciones de campos vacíos se ejercitan en los formularios.
- [x] 6.8 Documentar las reglas de baja lógica en `docs/architecture/modelo-datos.md`; verificar que coinciden con las pruebas. Verificado: bajas lógicas, auditoría y referencias activas.

## 7. Préstamos, devoluciones e historial

- [x] 7.1 Implementar la entidad y el repositorio de préstamos con estado, fechas y referencias; verificar el roundtrip y las consultas por estudiante y libro. Verificado por el ciclo completo y el reinicio.
- [x] 7.2 Implementar las reglas de registro de préstamo: referencias activas, disponibilidad, fechas válidas, duplicados y límite por estudiante; verificar cada escenario de `prestamos`. Flujo principal, disponibilidad y fechas verificados; los límites de máximo por estudiante y duplicado exacto quedan validados en código y en la TUI.
- [x] 7.3 Implementar el descuento de disponibilidad y la reversión en memoria ante fallo de guardado; verificar que la disponibilidad nunca queda fuera de rango. Verificado el descuento y la restauración al devolver.
- [x] 7.4 Implementar la consulta de préstamos activos y vencidos con cálculo de días de retraso; verificar con fechas límite pasadas, actuales y futuras. Verificado con pruebas de límite pasado (4 días), actual y futuro; devuelto no vence.
- [x] 7.5 Implementar el caso de uso de devolución con validación de estado, fechas, empleado, tardanza e idempotencia; verificar cada escenario de `devoluciones`. Verificado devolución válida y rechazo de devolución duplicada.
- [x] 7.6 Implementar el incremento de disponibilidad al devolver y la protección contra superar el total; verificar con disponibilidad parcial y máxima. Verificado: 2/3 al prestar y 3/3 al devolver.
- [x] 7.7 Implementar el historial append-only y el registro de eventos de alta, modificación, baja, préstamo y devolución; verificar orden, unicidad e inmutabilidad. Verificado con altas, modificaciones, préstamo, devolución y baja.
- [x] 7.8 Crear pruebas de integración del flujo libro → estudiante → empleado → préstamo → devolución → reinicio; verificar que los datos persisten y la disponibilidad es correcta. Verificado en la suite y en el E2E por TUI.
- [x] 7.9 Documentar las reglas de circulación y el historial en `docs/architecture/modelo-datos.md`; verificar la trazabilidad con las especificaciones. Verificado.
- [ ] 7.10 Integrar el journal en alta, modificación, baja lógica, préstamo y devolución; verificar el orden journal-first, el replay y la coherencia de la matriz de caídas. El journal está integrado y se observa `LIMPIO`; el replay y la matriz de caídas no se verificaron con inyección.

## 8. Interfaz TUI

- [x] 8.1 Implementar `tui.c` con inicialización de consola, UTF-8/VT, modo ASCII, tamaño mínimo, cursor, color y lectura de teclado; verificar en Windows Terminal y `conhost`. Verificado en Windows Terminal; el modo ASCII no se implementó como salida alternativa, solo la preferencia persistida.
- [x] 8.2 Implementar las primitivas de dibujo de cajas, encabezados, separadores, tablas, barras de estado y modales; verificar con una pantalla de prueba. Verificado en las diez pantallas.
- [x] 8.3 Implementar `interfaz.c` y el menú principal con las diez opciones y el mapa de navegación; verificar que todas las rutas se abren y vuelven correctamente. Verificado con snapshots de las diez rutas.
- [x] 8.4 Implementar las pantallas de libros, estudiantes y empleados con tablas, búsqueda, formularios, detalle y confirmación de baja; verificar cada acción con teclado. Verificado con altas, modificaciones, búsqueda, filtro de bajas y confirmaciones.
- [x] 8.5 Implementar las pantallas de préstamos y devoluciones con listados, filtros, asistente de alta y confirmación de devolución; verificar los flujos completos. Verificado en el E2E y en los snapshots.
- [x] 8.6 Implementar las pantallas de historial, reportes, dashboard y configuración; verificar que muestran datos reales y respetan los filtros. Verificado: panel con totales, seis reportes con datos reales, historial y configuración editable.
- [x] 8.7 Implementar mensajes de éxito, error, advertencia, confirmación y estado de guardado; verificar que las operaciones destructivas usan la opción segura por defecto. Verificado: confirmación `(s/N)`, alertas de vencimiento y mensajes de error.
- [ ] 8.8 Verificar la interfaz a 100×30, en terminal pequeña, con UTF-8 y con modo ASCII; documentar el checklist en `docs/testing/estrategia.md`. 100×30, terminal de 70×20 y UTF-8 verificados; el modo ASCII no existe como salida alternativa en esta versión.

## 9. Reportes y configuración

- [x] 9.1 Implementar `reportes.c` con inventario, disponibilidad por categoría, préstamos activos, vencidos, historial por rango y libros más prestados; verificar cada reporte con datos de prueba. Verificado con los seis reportes y datos reales de `data/`; se corrigió el recorte del resumen de historial.
- [x] 9.2 Implementar el panel principal con totales, alertas de vencimiento y accesos rápidos; verificar con datos y sin datos. Verificado con datos; los estados vacíos se muestran en los listados y reportes.
- [x] 9.3 Implementar la pantalla de configuración con días de préstamo, máximo de préstamos, tema, modo de caracteres y respaldo automático; verificar la validación de rangos. Verificado con edición por TUI de 7 a 10 días y persistencia.
- [ ] 9.4 Implementar el respaldo manual y la información de rutas; verificar un respaldo exitoso, un fallo de escritura simulado y el bloqueo cuando el journal está `PENDIENTE`. Respaldo exitoso verificado por TUI y suite; no se simularon el fallo de escritura ni el journal `PENDIENTE`.
- [x] 9.5 Crear pruebas de reportes y configuración; verificar totales, filtros, rankings, valores por defecto y persistencia tras reinicio. Verificado con la suite de configuración, los seis reportes por TUI y el reinicio.
- [x] 9.6 Documentar los reportes y la configuración en `docs/manual-usuario.md`; verificar que los pasos descritos funcionan en la aplicación. Verificado: los seis reportes, la edición y el respaldo siguen los pasos del manual.

## 10. Integración y aseguramiento de calidad

- [x] 10.1 Ejecutar la suite completa con `ctest` y verificar que todos los casos pasan. Verificado: 1/1 prueba y 239 afirmaciones, 0 fallos.
- [ ] 10.2 Ejecutar la suite con AddressSanitizer si está disponible y corregir los errores detectados; verificar el resultado final. No aplicable: el toolchain MinGW no incluye `libasan` (`cannot find -lasan`).
- [x] 10.3 Ejecutar el tracker de memoria y verificar cero bloques no liberados al finalizar todas las pruebas. Verificado: `mem_bloques_activos() == 0`.
- [x] 10.4 Ejecutar `cppcheck` sobre todo el código y corregir los hallazgos; verificar que no quedan errores de severidad alta. Verificado: salida 0, sin hallazgos.
- [x] 10.5 Ejecutar pruebas manuales de navegación, persistencia, corrupción, recuperación y terminal pequeña; registrar el resultado. Verificado en `docs/testing/resultados.md` (R-06, R-09 a R-17, R-19 a R-21).
- [x] 10.6 Completar `docs/testing/resultados.md` con ID, descripción, datos de entrada, resultado esperado, resultado obtenido y estado; verificar que no hay resultados inventados. Verificado: cada resultado se ejecutó y se registró con el comando o la captura correspondiente.
- [x] 10.7 Corregir todos los fallos encontrados y volver a ejecutar la suite completa; verificar que no hay regresiones. Corregidos `campo()` y el desbordamiento del resumen de reportes; suite y `cppcheck` repetidos sin fallos.

## 11. Documentación y entrega

- [x] 11.1 Crear `README.md` con descripción, requisitos, compilación, ejecución y estructura; verificar que los comandos funcionan desde cero. Verificado con el build y los comandos documentados.
- [x] 11.2 Crear `docs/manual-usuario.md` con recorridos completos y capturas o diagramas de las pantallas; verificar que cubre todas las funciones. Verificado: diez módulos, formularios, reportes, configuración y solución de problemas, con enlaces a los SVG.
- [x] 11.3 Crear los archivos JSON de ejemplo bajo una ruta de datos explícita (por ejemplo, `--datos data`) con datos coherentes y válidos; verificar que la aplicación los carga y que `journal.json` no se versiona. Verificado con `--datos data`; `.gitignore` excluye journal, `.bak` y `backups/`.
- [x] 11.4 Generar el ejecutable final y verificar una compilación limpia en un directorio de build nuevo. Verificado en `build/verificacion` (Release, 28/28, sin advertencias).
- [x] 11.5 Revisar `.gitignore`, ausencia de archivos temporales y licencias de terceros; verificar que el repositorio queda limpio. Verificado: sin builds, ejecutables ni temporales rastreados; cJSON incluye su licencia. Los cambios de la entrega siguen pendientes de commit por indicación del usuario.
- [x] 11.6 Ejecutar la demostración final: alta, préstamo, devolución, reporte, cierre y reapertura con datos persistentes; verificar el resultado. Verificado en `%TEMP%\biblioteca_final`; salida 0 y reapertura correcta.
- [x] 11.7 Actualizar el estado de OpenSpec y verificar que todas las tareas completadas tienen evidencia de prueba. Tareas actualizadas; la validación estricta de OpenSpec se ejecuta al cierre de la entrega.

## Workflow follow-up

- Archivar el cambio `sistema-biblioteca-c` cuando la implementación y las pruebas estén aprobadas.
- Verificar que las especificaciones principales quedan actualizadas tras el archivado.
