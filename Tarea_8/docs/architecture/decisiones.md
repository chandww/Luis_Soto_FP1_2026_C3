# Registro de Decisiones Arquitectónicas

## 1. Propósito

Este documento registra las decisiones arquitectónicas aprobadas del Sistema de Gestión de Biblioteca. Cada decisión incluye contexto, decisión, alternativas consideradas y consecuencias. Las decisiones P-01 a P-10 provienen del diseño aprobado en la Etapa 0 y la Etapa 1. La decisión P-11 se incorpora en la Etapa 2 para resolver el riesgo C-04 mediante un journal transaccional de un solo registro.

Las decisiones no sustituyen a las especificaciones. Si una decisión entrara en contradicción con una especificación, se detendría el trabajo y se consultaría antes de modificarla. En la Etapa 2 no se modificó ninguna especificación.

## 2. Índice

| ID | Decisión | Estado |
|---|---|---|
| P-01 | Arquitectura por capas con fachada `app_*` | Aprobada |
| P-02 | Colecciones dinámicas con campos de texto de tamaño fijo | Aprobada |
| P-03 | Memoria centralizada con tracker de pruebas | Aprobada |
| P-04 | Fechas como estructura civil | Aprobada |
| P-05 | Identificadores monotónicos persistidos | Aprobada |
| P-06′ | Orden de guardado con journal-first y disponibilidad al final | Aprobada en Etapa 2; sustituye a P-06 |
| P-07 | Baja lógica con auditoría | Aprobada |
| P-08 | Persistencia JSON separada con guardado atómico | Aprobada |
| P-09 | cJSON 1.7.19 vendorizado | Aprobada |
| P-10 | TUI nativa Win32 + ANSI y build CMake/Ninja/CTest | Aprobada |
| P-11 | Journal transaccional de un solo registro | Aprobada en Etapa 2; resuelve C-04 |

## 3. P-01 — Arquitectura por capas con fachada `app_*`

**Contexto.** El sistema debe separar presentación, reglas de negocio y persistencia para poder probar cada parte y evitar que la TUI dependa de archivos o de cJSON.

**Decisión.** Organizar el código en cinco capas: entrada (`main`), presentación (`ui`), aplicación (`app`), dominio (`dominio`) y utilidades (`util`), con persistencia (`persistencia`) y servicios (`servicios`) como capas de apoyo. La UI se comunica exclusivamente mediante la fachada `app_*`. `main.c` es el *composition root*.

**Regla de dependencia.** Presentación → `app.h` y utilidades puras de formato. Aplicación → dominio, persistencia, servicios y utilidades. Persistencia → dominio, utilidades, cJSON y Win32. Dominio → utilidades. Ninguna flecha de la UI apunta a dominio, persistencia, journal, cJSON, archivos o Win32.

**Alternativas consideradas.**

- *Todo en `main.c`*: descartado por falta de mantenibilidad y de pruebas aisladas.
- *Repositorios que se guarden solos*: descartado porque mezcla reglas de negocio con E/S.
- *UI que lea JSON directamente*: descartado porque acopla presentación y persistencia.

**Consecuencia.** La UI solo incluye `app.h`, cabeceras de `ui` y utilidades puras de formato. Las vistas son instantáneas de solo lectura válidas hasta la siguiente mutación. Las pruebas de dominio y persistencia no necesitan terminal.

## 4. P-02 — Colecciones dinámicas con campos de texto de tamaño fijo

**Contexto.** El enunciado exige memoria dinámica real para las colecciones y un número de registros no limitado.

**Decisión.** Cada colección usa un arreglo dinámico con puntero, longitud y capacidad, que crece por duplicación. Los campos escalares de texto usan buffers de tamaño fijo validado.

**Alternativas consideradas.**

- *Arreglos estáticos de registros*: prohibido por el enunciado.
- *Cadenas dinámicas por campo*: multiplica asignaciones, copias profundas y puntos de fuga; se descarta para el alcance académico.
- *Listas enlazadas*: válidas, pero con peor localidad de caché y sin ventaja para este volumen.

**Consecuencia.** El requisito de memoria dinámica se cumple donde el número de elementos es ilimitado. La validación comprueba que el texto quepa antes de copiarlo. La baja física mueve los elementos posteriores.

## 5. P-03 — Memoria centralizada con tracker de pruebas

**Contexto.** Se necesita evidencia de reserva, crecimiento y liberación correctos, y ASan no está disponible de forma fiable en este WinLibs.

**Decisión.** Centralizar reserva, reserva inicializada, reasignación, liberación y crecimiento en `memoria.c`. En builds de prueba se habilita un tracker con archivo, línea, tamaño, contador de bloques activos, informe de fugas e inyección de fallos.

**Alternativas consideradas.**

- *`malloc`/`free` directos en cada módulo*: dispersión y riesgo de omitir comprobaciones.
- *Solo AddressSanitizer*: útil como complemento, pero no garantizado en MinGW.

**Consecuencia.** Las funciones de memoria no pierden el puntero original cuando `realloc` falla. Todas las asignaciones del proyecto pasan por `memoria.h`. Las pruebas terminan con cero bloques activos.

## 6. P-04 — Fechas como estructura civil

**Contexto.** Las reglas de préstamo, devolución y vencimiento exigen fechas estrictas y comparaciones estables.

**Decisión.** Representar fechas con `{anio, mes, dia}` y marcas de tiempo con `{fecha, hora, minuto, segundo}`. Validar exactamente `YYYY-MM-DD`; comparar y sumar días con aritmética civil, sin `mktime`.

**Alternativas consideradas.**

- *`time_t` y `mktime`*: normalización silenciosa y dependencia de zona horaria.
- *Biblioteca externa de fechas*: innecesaria para el alcance.

**Consecuencia.** Se rechazan fechas imposibles como `2023-02-29` y `2025-04-31`. La fecha local se obtiene una sola vez por operación y es inyectable en pruebas.

## 7. P-05 — Identificadores monotónicos persistidos

**Contexto.** Los préstamos, devoluciones e historial referencian entidades por identificador; reutilizar un ID rompería la auditoría.

**Decisión.** Cada archivo de datos incluye `siguiente_id`. El ID se asigna al crear y nunca se reutiliza, aunque el registro se elimine físicamente. Al cargar se repara solo hacia arriba: `max(actual, max_id + 1)`.

**Alternativas consideradas.**

- *Calcular `max(id) + 1` al cargar*: reutiliza IDs tras eliminar el máximo.
- *UUID*: más complejo de mostrar y escribir en una TUI académica.

**Consecuencia.** La Etapa 2 amplía esta decisión con la reserva de IDs en el journal y la reparación tras restaurar un `.bak`, descritas en P-11 y en `modelo-datos.md`, sección 9.

## 8. P-06′ — Orden de guardado con journal-first y disponibilidad al final

**Contexto.** Una operación auditable escribe entre dos y tres archivos. Si el proceso muere entre reemplazos, la entidad y su evento pueden quedar desalineados. P-06 original definía un orden secuencial sin journal.

**Decisión.** Toda operación auditable escribe primero el journal `PENDIENTE`, después los archivos de datos en un orden fijo y, al final, el journal `LIMPIO`.

| Operación | Orden durable |
|---|---|
| Alta, modificación o baja lógica | `journal PENDIENTE` → entidad → `historial` → `journal LIMPIO` |
| Préstamo | `journal PENDIENTE` → `prestamos` → `historial` → `libros` → `journal LIMPIO` |
| Devolución | `journal PENDIENTE` → `prestamos` → `historial` → `libros` → `journal LIMPIO` |
| Configuración | `configuracion` (sin journal) |

Reglas:

- El archivo crítico se escribe antes que el historial.
- `libros.json` va al final porque la disponibilidad es derivada y reparable al cargar.
- El éxito se informa solo después de que el journal quede `LIMPIO`.
- Si falla cualquier paso, el journal permanece `PENDIENTE` y no se informa éxito.

**Alternativas consideradas.**

- *P-06 original: entidad → historial → derivado, sin journal*: más simple, pero deja huecos de auditoría irrecuperables en CRUD. Sustituida.
- *Historial primero*: produciría eventos huérfanos que afirman operaciones no persistidas; descartada.

**Consecuencia.** El orden secuencial queda subordinado al journal. La disponibilidad sigue siendo derivada, pero ya no es la única red de seguridad. P-06′ es coherente con P-08 y P-11.

## 9. P-07 — Baja lógica con auditoría

**Contexto.** El sistema debe conservar historial y referencias, pero el usuario espera que un registro dado de baja desaparezca de las operaciones.

**Decisión.** Un libro, estudiante o empleado con historial no se borra físicamente: se marca `eliminado = true` y se excluye de listados operativos y operaciones nuevas. La eliminación física solo se permite si nunca tuvo préstamos ni eventos. Una baja con préstamos activos se rechaza.

**Alternativas consideradas.**

- *Borrado físico siempre*: rompe referencias y deja historial huérfano.
- *Bloquear cualquier baja con historial*: demasiado restrictivo.

**Consecuencia.** Las consultas operativas filtran `eliminado = false`; las consultas históricas resuelven el registro y muestran su estado. La baja lógica genera un evento `BAJA`; la eliminación física, por definición, no tiene historial asociado y no genera evento.

## 10. P-08 — Persistencia JSON separada con guardado atómico

**Contexto.** Se requieren archivos JSON de texto plano, inspeccionables y recuperables ante corrupción.

**Decisión.** Usar seis archivos de datos: `libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `historial.json` y `configuracion.json`. Cada archivo tiene `version`, su colección y, salvo configuración, `siguiente_id`. Cada guardado escribe un temporal en el mismo directorio, lo valida, respalda el original en `.bak` y reemplaza con `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`.

**Protocolo.**

1. Serializar el documento completo en memoria.
2. Escribir `archivo.json.tmp` con `FILE_FLAG_WRITE_THROUGH`.
3. Escribir todo el buffer comprobando escrituras parciales.
4. Ejecutar `FlushFileBuffers`.
5. Cerrar y reabrir el temporal; validar con `cJSON_ParseWithOpts`.
6. Copiar el original a `.bak` y sincronizar el respaldo.
7. Reemplazar con `MoveFileExW`.
8. Ante fallo, eliminar el temporal y conservar el original.

**Alternativas consideradas.**

- *Un único JSON gigante*: incumple la organización solicitada y amplía el impacto de una corrupción.
- *Escritura directa*: puede destruir datos si el proceso falla.
- *Base de datos embebida*: prohibida por el enunciado.

**Consecuencia.** La Etapa 2 mantiene los seis archivos como fuente de verdad y añade un séptimo archivo de control, el journal, que no es una colección de datos. Esto se documenta como tensión C-09 resuelta.

## 11. P-09 — cJSON 1.7.19 vendorizado

**Contexto.** Se necesita un parser JSON maduro sin dependencias de build externas.

**Decisión.** Usar cJSON 1.7.19 en `third_party/cJSON`, con su licencia MIT. cJSON queda confinado a `json.c`, `almacenamiento.c` y `journal.c`.

**Alternativas consideradas.**

- *Parser propio*: alto riesgo en escapes, Unicode, números y anidamiento.
- *json-c*: dependencia adicional sin ventaja para este tamaño.

**Consecuencia.** El dominio no conoce cJSON. Las cabeceras públicas de persistencia no exponen tipos de cJSON.

## 12. P-10 — TUI nativa Win32 + ANSI y build CMake/Ninja/CTest

**Contexto.** Se requiere una TUI navegable por teclado, sin dependencias gráficas, y un build reproducible en Windows.

**Decisión.** Implementar la TUI sobre la consola Win32 con salida ANSI/VT, UTF-8 con respaldo ASCII, búfer alternativo, cursor oculto y repintado por celdas. Usar CMake como sistema principal, Ninja como generador por defecto, CTest para la suite y un `Makefile` delgado como alternativa. Compilar como C17 con `-Wall -Wextra -Wpedantic -Wshadow -Wformat=2`; `-Werror` en el preset de pruebas para el código propio.

**Alternativas consideradas.**

- *PDCursesMod*: viable, pero añade dependencia, configuración y particularidades Unicode.
- *ncurses*: no es nativa en Windows.
- *Solo Makefile*: menos portable y con peor integración de pruebas.

**Consecuencia.** `tui.c` aísla la consola; las pantallas no llaman a Win32. La Etapa 2 solo documenta; la estructura de build se crea en la Etapa 3. Las pruebas usan directorios temporales y no tocan `data/`.

## 13. P-11 — Journal transaccional de un solo registro

### 13.1 Contexto

El diseño original guardaba cada archivo de forma atómica, pero no ofrecía atomicidad entre archivos. Una operación auditable escribe al menos dos archivos y, en circulación, tres:

```text
préstamo:    prestamos.json  +  historial.json  +  libros.json
devolución:  prestamos.json  +  historial.json  +  libros.json
CRUD:        entidad.json    +  historial.json
```

Un cierre inesperado entre dos reemplazos podía dejar:

1. La entidad guardada y el evento ausente: **hueco de auditoría** (C-04).
2. El evento guardado y la entidad ausente: **evento huérfano**.
3. La disponibilidad desactualizada: reparable al cargar, porque es derivada.

La asimetría decisiva es que un préstamo o una devolución se pueden reconstruir desde `prestamos.json`, pero un alta, modificación o baja lógica no se puede reconstruir con fiabilidad desde la entidad: el registro actual no dice qué operación ocurrió, cuándo ni quién fue el responsable. Un evento reconstruido sería una invención.

### 13.2 Decisión

Adoptar un journal de intención de un solo registro, con dos estados explícitos: `PENDIENTE` y `LIMPIO`.

- Antes de mutar cualquier archivo de datos se escribe de forma durable un registro `PENDIENTE` con todos los datos de la operación: tipo, clave de idempotencia, IDs reservados, objetivos de `siguiente_id`, payload normalizado y evento completo con su timestamp original.
- Después de que la entidad, el historial y el derivado estén durables, se escribe `LIMPIO`.
- Al arrancar, un `PENDIENTE` se reproduce en modo *roll-forward* e idempotente.
- El archivo puede permanecer en disco en estado `LIMPIO`; no se borra después de cada operación.
- La configuración no usa journal porque no genera evento de auditoría.

### 13.3 Alternativas consideradas

| Alternativa | Descripción | Motivo de descarte o adopción |
|---|---|---|
| A. Guardado secuencial actual | Entidad → historial → derivado, con `.bak` y reconciliación al cargar | No recupera eventos de CRUD; deja C-04 como riesgo residual |
| B. Journal de intención | Un registro `PENDIENTE`/`LIMPIO` antes y después de los datos | **Adoptada**: mínimo mecanismo que cubre los cinco tipos de evento sin cambiar la fuente de verdad |
| C. Ledger como fuente de verdad | Historial o registro de transacciones autoritativo, con proyecciones y snapshots | Sobredimensionada; cambia la fuente de verdad, exige payloads, compactación y tensa varias especificaciones |

### 13.4 Garantía

> Toda operación cuya intención quedó registrada de forma durable en el journal tendrá su registro y su evento; si el proceso termina de forma anormal, el siguiente arranque la completa de forma idempotente.

Si la caída ocurre antes de que el journal esté durable, la operación no fue aceptada: no se informó éxito y no hay nada que recuperar. La garantía es práctica: depende de que `FlushFileBuffers` y `MOVEFILE_WRITE_THROUGH` confirmen la durabilidad y de que el journal no se pierda ni se manipule externamente.

### 13.5 Estados y atomicidad

| Estado | Contenido | Transición |
|---|---|---|
| `PENDIENTE` | `version`, `estado`, `tipo`, `creado_en`, `clave`, `ids_reservados`, `siguiente_id_objetivo`, `payload`, `evento` | Se escribe antes de tocar datos |
| `LIMPIO` | `version`, `estado`, `actualizado_en` | Se escribe después de que todos los archivos estén durables |

Cada estado se escribe como un documento completo: temporal en el mismo directorio, `FlushFileBuffers`, validación con cJSON, `.bak` sincronizado y `MoveFileExW` con `MOVEFILE_WRITE_THROUGH`. Nunca se edita el journal en sitio. Si el proceso muere durante la transición, en disco queda el estado anterior o el nuevo, nunca una mezcla.

Un `PENDIENTE` inválido o incompleto se rechaza; un `LIMPIO` que contenga `payload`, `evento`, `ids_reservados` o `siguiente_id_objetivo` también se rechaza. Si el journal principal está corrupto, se intenta `journal.json.bak`; si ambos fallan, se entra en solo lectura.

### 13.6 Replay y conflictos

El replay es *roll-forward*: completa lo que falte y verifica lo que ya exista.

1. Valida el estado y el esquema del journal.
2. Recarga y repara los archivos implicados.
3. Busca la entidad por el ID reservado: si no existe, la crea; si existe con el mismo contenido, omite; si difiere, conflicto.
4. Busca el evento por su ID: si no existe, lo añade con el timestamp original; si existe igual, omite; si difiere, conflicto.
5. Aplica `siguiente_id_objetivo` sin disminuir el valor actual.
6. Recalcula la disponibilidad si es circulación.
7. Escribe `LIMPIO` e informa qué operación se completó.

Ante un conflicto no se sobrescribe, no se renumera y no se inventan datos: la aplicación entra en solo lectura y muestra el diagnóstico. Las fechas y timestamps se toman del journal; nunca se recalculan con la fecha del replay. Esto evita duplicados sutiles.

### 13.7 Protección de identificadores

- Los IDs se reservan en el journal antes de mutar datos.
- `siguiente_id` se repara solo hacia arriba: `max(actual, max_id + 1, siguiente_id_objetivo, id_reservado + 1)`.
- Un ID reservado ocupado por otro registro produce conflicto, no renumeración.
- Al restaurar un `.bak` anterior, el replay crea el registro con el ID reservado y no retrocede `siguiente_id`.
- Al restaurar un `.bak` posterior, el replay detecta el registro y el evento, y no los duplica.
- La eliminación física del registro con el ID máximo no reduce `siguiente_id`.

### 13.8 Respaldo

El respaldo manual y el automático solo se ejecutan con el journal en `LIMPIO`.

- Si está `PENDIENTE`, primero se intenta el replay.
- Si el replay termina y deja `LIMPIO`, se puede continuar.
- Si no puede completarse, el respaldo se bloquea y se informa.
- Nunca se copia un estado con una operación pendiente ni se omite el journal del respaldo.

### 13.9 Consecuencias

- C-04 queda mitigado por diseño para las operaciones journaladas.
- Los seis archivos siguen siendo la fuente de verdad; el journal es un archivo de control, no una colección.
- Se añade el módulo `persistencia/journal.c/.h` y el archivo `journal.json` con `.tmp` y `.bak`.
- La UI no conoce el journal; solo muestra el resultado del replay y el modo de solo lectura.
- Se añaden pruebas de inyección de fallos en cada punto del protocolo.
- Riesgos residuales: R-04a pérdida o corrupción del journal y su `.bak`; R-04b roll-forward de una operación no vista como exitosa; R-04c conflicto entre journal y estado recuperado; R-04d journal no escribible; R-04e límite práctico de durabilidad del sistema operativo.

### 13.10 Relación con otras decisiones

- **P-05:** la reserva de IDs en el journal amplía la monotonía persistida.
- **P-06′:** fija el orden journal-first y journal-last.
- **P-08:** el journal reutiliza el mismo protocolo atómico por archivo; no sustituye los seis archivos.
- **P-01:** el journal vive en persistencia y no se expone a la UI.

## 14. Riesgos residuales

| ID | Riesgo | Mitigación |
|---|---|---|
| R-04a | Pérdida o corrupción del journal y su `.bak` | Respaldo manual, `.bak` sincronizado, validación y solo lectura si ambos fallan |
| R-04b | Roll-forward de una operación que el usuario no vio como exitosa | Se informa al arrancar qué operación se completó y se permite revisarla |
| R-04c | Conflicto entre el journal y el estado recuperado desde `.bak` | No se sobrescribe; solo lectura y diagnóstico |
| R-04d | El journal no se puede escribir (disco lleno, permisos) | Se rechaza la operación; no se informa éxito; se conserva el estado anterior |
| R-04e | El sistema operativo o el disco no respetan la durabilidad | `FlushFileBuffers` + `MOVEFILE_WRITE_THROUGH`; límite práctico documentado |

## 15. Referencias

- `openspec/changes/sistema-biblioteca-c/design.md`
- `openspec/changes/sistema-biblioteca-c/proposal.md`
- `openspec/changes/sistema-biblioteca-c/tasks.md`
- `docs/architecture/arquitectura.md`
- `docs/architecture/modelo-datos.md`
- `docs/architecture/persistencia.md`
