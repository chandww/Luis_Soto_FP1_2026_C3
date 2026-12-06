# Modelo de Datos y Reglas de Dominio

## 1. Propósito y alcance

Este documento define las entidades, campos, límites, invariantes, relaciones, reglas de validación y reglas de circulación del Sistema de Gestión de Biblioteca. Es la fuente de verdad para el modelo de datos y para la protección de identificadores. No contiene código ni crea archivos de datos.

Los comportamientos exigibles están en las doce especificaciones de `openspec/changes/sistema-biblioteca-c/specs/`. Este documento explica cómo se representan y se validan esos comportamientos.

## 2. Convenciones

- **Identificadores:** enteros positivos de 32 bits, únicos por colección, asignados de forma monotónica y nunca reutilizados.
- **Texto:** UTF-8 válido, sin BOM, con buffers de tamaño fijo y límites expresados en bytes, sin contar el terminador NUL.
- **Booleanos:** `true`/`false` en JSON; `bool` en memoria.
- **Fechas:** `YYYY-MM-DD` en JSON; estructura civil `{anio, mes, dia}` en memoria.
- **Marcas de tiempo:** `YYYY-MM-DD HH:MM:SS` en JSON y en el historial.
- **Nulos:** un campo opcional se representa con `null` en JSON y con un valor centinela explícito en memoria (`0` para IDs, fecha vacía para fechas).
- **Orden:** las colecciones conservan el orden de inserción; el historial se consulta en orden cronológico descendente.
- **Normalización antes de validar:** los textos se recortan y se colapsan espacios; las claves naturales se normalizan antes de comprobar unicidad.
- **Nunca se confía en el archivo:** todo dato cargado se valida antes de habilitar operaciones.

## 3. Entidades

### 3.1 Libro

| Campo | Tipo | Límite / regla |
|---|---|---|
| `id` | entero | `> 0`, único, inmutable |
| `isbn` | texto | ISBN-10 o ISBN-13 canónico, sin guiones ni espacios; máximo 13 bytes |
| `titulo` | texto | Obligatorio, máximo 200 bytes |
| `autor` | texto | Obligatorio, máximo 120 bytes |
| `editorial` | texto | Obligatorio, máximo 120 bytes |
| `anio` | entero | `1 <= anio <= año actual` |
| `categoria` | texto | Obligatorio, máximo 60 bytes |
| `cantidad_total` | entero | `1 <= total <= 9999` |
| `cantidad_disponible` | entero | Derivado; `0 <= disponible <= total` |
| `eliminado` | booleano | `false` por defecto; baja lógica |

Invariantes:

- `id > 0` y único.
- `isbn` único entre todos los libros, incluidos los dados de baja.
- `cantidad_disponible = cantidad_total − préstamos activos`, acotada a `[0, cantidad_total]`.
- No se puede reducir `cantidad_total` por debajo del número de préstamos activos.
- Un libro dado de baja no se ofrece para préstamos nuevos ni aparece en listados operativos.
- La baja con préstamos activos se rechaza.
- La eliminación física solo se permite si nunca tuvo préstamos ni eventos asociados.

### 3.2 Estudiante

| Campo | Tipo | Límite / regla |
|---|---|---|
| `id` | entero | `> 0`, único, inmutable |
| `matricula` | texto | Obligatoria, máximo 30 bytes, alfanumérica con guion, mayúsculas |
| `nombre` | texto | Obligatorio, máximo 120 bytes |
| `carrera` | texto | Obligatoria, máximo 80 bytes |
| `correo` | texto | Obligatorio, máximo 120 bytes, estructura básica válida, minúsculas |
| `telefono` | texto | Obligatorio, máximo 30 bytes, 7–15 dígitos, `+` y separadores permitidos |
| `eliminado` | booleano | `false` por defecto; baja lógica |

Invariantes:

- `id > 0` y único.
- `matricula` única entre todos los estudiantes, incluidos los dados de baja.
- Un estudiante dado de baja no puede recibir préstamos nuevos.
- La baja con préstamos activos se rechaza.
- La eliminación física solo se permite si nunca tuvo préstamos ni eventos asociados.

### 3.3 Empleado

| Campo | Tipo | Límite / regla |
|---|---|---|
| `id` | entero | `> 0`, único, inmutable |
| `nombre` | texto | Obligatorio, máximo 120 bytes |
| `cedula` | texto | Obligatoria, máximo 30 bytes, alfanumérica con guion, mayúsculas |
| `cargo` | texto | Obligatorio, máximo 80 bytes |
| `correo` | texto | Obligatorio, máximo 120 bytes, estructura básica válida, minúsculas |
| `telefono` | texto | Obligatorio, máximo 30 bytes, 7–15 dígitos, `+` y separadores permitidos |
| `eliminado` | booleano | `false` por defecto; baja lógica |

Invariantes:

- `id > 0` y único.
- `cedula` única entre todos los empleados, incluidos los dados de baja.
- Un empleado dado de baja no puede registrar préstamos ni devoluciones.
- La baja con operaciones activas se rechaza.
- La eliminación física solo se permite si nunca tuvo préstamos, devoluciones ni eventos asociados.

### 3.4 Préstamo

| Campo | Tipo | Límite / regla |
|---|---|---|
| `id` | entero | `> 0`, único, inmutable |
| `libro_id` | entero | Referencia existente y activa |
| `estudiante_id` | entero | Referencia existente y activa |
| `empleado_prestamo_id` | entero | Referencia existente y activa |
| `fecha_prestamo` | fecha | Válida, no futura |
| `fecha_limite` | fecha | Válida, `>= fecha_prestamo` |
| `estado` | enumerado | `ACTIVO` o `DEVUELTO` |
| `fecha_devolucion` | fecha o nulo | Obligatoria si `estado = DEVUELTO`; nula si `ACTIVO` |
| `empleado_devolucion_id` | entero o nulo | Obligatorio si `estado = DEVUELTO`; nulo si `ACTIVO` |
| `es_tardia` | booleano | Solo puede ser `true` si `estado = DEVUELTO` y la fecha real supera el límite |

Invariantes:

- `id > 0` y único.
- `fecha_limite >= fecha_prestamo`.
- `fecha_devolucion` no puede ser anterior a `fecha_prestamo` ni posterior a hoy.
- Un préstamo `DEVUELTO` conserva sus fechas, el empleado de devolución y la bandera de tardanza.
- No se permite volver de `DEVUELTO` a `ACTIVO` ni devolver dos veces.
- Un estudiante no puede tener dos préstamos activos del mismo libro.
- El número de préstamos activos por estudiante no puede superar el máximo configurado.

### 3.5 Evento de historial

| Campo | Tipo | Límite / regla |
|---|---|---|
| `id` | entero | `> 0`, único, inmutable |
| `timestamp` | fecha y hora | Válida, con segundos |
| `tipo` | enumerado | `ALTA`, `MODIFICACION`, `BAJA`, `PRESTAMO`, `DEVOLUCION` |
| `entidad` | enumerado | `LIBRO`, `ESTUDIANTE`, `EMPLEADO`, `PRESTAMO` |
| `entidad_id` | entero | Referencia por tipo e identificador; puede apuntar a un registro dado de baja |
| `empleado_id` | entero o nulo | Responsable cuando corresponde; nulo en operaciones sin empleado |
| `descripcion` | texto | Obligatoria, máximo 256 bytes |

Invariantes:

- `id > 0` y único.
- El historial es append-only: no se modifica ni se elimina desde la interfaz.
- Los eventos se conservan aunque la entidad referenciada se dé de baja.
- El orden cronológico se determina por `timestamp` y, en empate, por `id`.
- Un evento de préstamo incluye libro, estudiante y empleado responsable.
- Un evento de devolución incluye préstamo, fecha real y condición de tardanza.

### 3.6 Configuración

| Campo | Tipo | Valor por defecto | Regla |
|---|---|---|---|
| `dias_prestamo` | entero | 7 | `1 <= dias <= 365` |
| `max_prestamos_estudiante` | entero | 3 | `1 <= maximo <= 100` |
| `tema` | enumerado | `OSCURO` | `OSCURO` o `CLARO` |
| `utf8` | enumerado | `AUTO` | `AUTO`, `SI` o `NO` |
| `respaldo_automatico` | booleano | `true` | — |

Si el archivo no existe o no es válido, se usan los valores por defecto. Un valor inválido no se aplica y se conserva la configuración anterior.

### 3.7 Registro de journal

El journal no es una entidad de negocio ni una colección de datos. Es un archivo de control con un solo registro, que puede estar en dos estados: `PENDIENTE` o `LIMPIO`.

| Campo | Tipo | Obligatorio en `PENDIENTE` | Obligatorio en `LIMPIO` |
|---|---|---|---|
| `version` | entero | Sí, `1` | Sí, `1` |
| `estado` | enumerado | `PENDIENTE` | `LIMPIO` |
| `tipo` | enumerado | `ALTA`, `MODIFICACION`, `BAJA`, `PRESTAMO`, `DEVOLUCION` | No |
| `creado_en` | fecha y hora | Sí | No |
| `actualizado_en` | fecha y hora | No | Sí |
| `clave` | texto | Sí, clave de idempotencia legible | No |
| `ids_reservados` | objeto | Sí; IDs de entidad y de evento | No |
| `siguiente_id_objetivo` | objeto | Sí; valores mínimos que deben quedar en cada archivo | No |
| `payload` | objeto | Sí; datos completos y normalizados de la operación | No |
| `evento` | objeto | Sí; evento completo con su ID y timestamp originales | No |

Reglas:

- Un documento `PENDIENTE` debe validar todos sus campos antes de usarse.
- Un documento `LIMPIO` no debe contener `payload`, `evento`, `ids_reservados` ni `siguiente_id_objetivo`.
- El estado no puede ser distinto de `PENDIENTE` o `LIMPIO`.
- El timestamp del evento se guarda en el journal y no se recalcula durante el replay.
- Las fechas de préstamo y devolución se guardan en el journal y no se recalculan con la fecha del replay.
- El journal se escribe y se valida de forma atómica en ambos estados; nunca se edita en sitio.
- El archivo puede permanecer en disco después de una operación; no es necesario borrarlo.

El formato y el protocolo están en `persistencia.md`.

## 4. Límites de campos

Los límites se expresan en bytes UTF-8, sin contar el NUL. La copia valida que el texto sea UTF-8 y que el corte no parta un carácter multibyte.

| Entidad | Campo | Máximo |
|---|---|---:|
| Libro | `isbn` | 13 |
| Libro | `titulo` | 200 |
| Libro | `autor` | 120 |
| Libro | `editorial` | 120 |
| Libro | `categoria` | 60 |
| Estudiante | `matricula` | 30 |
| Estudiante | `nombre` | 120 |
| Estudiante | `carrera` | 80 |
| Estudiante | `correo` | 120 |
| Estudiante | `telefono` | 30 |
| Empleado | `cedula` | 30 |
| Empleado | `nombre` | 120 |
| Empleado | `cargo` | 80 |
| Empleado | `correo` | 120 |
| Empleado | `telefono` | 30 |
| Historial | `descripcion` | 256 |
| Journal | documento completo | 64 KiB |
| Archivo de datos | documento completo | 64 MiB |

## 5. Validación

### 5.1 Niveles

1. **Sintáctica** (`validacion.c`): obligatoriedad, longitud, caracteres, ISBN, correo, teléfono, enteros y fechas.
2. **Semántica** (dominio y `app`): unicidad, referencias existentes y activas, disponibilidad, límite de préstamos, duplicados, transiciones de estado y fechas relativas.

La UI puede validar de forma anticipada para dar retroalimentación, pero la validación definitiva siempre ocurre en el dominio o en la fachada `app_*`. Nunca se confía en la validación de la UI.

### 5.2 Reglas por dato

| Dato | Validación | Normalización |
|---|---|---|
| Campos de texto | No vacío, no solo espacios, máximo en bytes, UTF-8 válido, sin caracteres de control | Recorte y colapso de espacios internos |
| ISBN-10/13 | Longitud, caracteres permitidos y dígito verificador | Quitar guiones/espacios, `X` mayúscula, almacenar canónico |
| Correo | Una `@`, dominio con punto, sin espacios, máximo 120 | Recorte y minúsculas |
| Teléfono | 7–15 dígitos, `+` y separadores permitidos | Conservar `+` inicial y dígitos |
| Matrícula/cédula | No vacío, máximo 30, alfanumérico con guion | Recorte y mayúsculas |
| Año de libro | `1 <= año <= año actual` | — |
| Cantidades | `1 <= total <= 9999`, `0 <= disponible <= total` | — |
| Fechas | Formato exacto, fecha existente, bisiesto correcto | — |
| Identificadores | Entero `> 0`, único en su colección | — |

### 5.3 Unicidad

- ISBN único entre libros, incluidos los dados de baja.
- Matrícula única entre estudiantes, incluidas las bajas.
- Cédula única entre empleados, incluidos los dados de baja.
- IDs únicos por colección.
- IDs de eventos únicos.
- La unicidad se valida al crear, al modificar y al cargar.

### 5.4 Referencias

- Un préstamo debe referenciar un libro, un estudiante y un empleado existentes y activos.
- Una devolución debe referenciar un préstamo existente y un empleado existente y activo.
- Un evento puede referenciar una entidad dada de baja; el historial conserva la información histórica.
- Al cargar, una referencia inexistente se informa y no se habilitan operaciones sobre el registro inconsistente hasta resolverla.

## 6. Relaciones e integridad referencial

```text
Libro 1 ──── N Prestamo N ──── 1 Estudiante
                  │
                  ├── 1 Empleado (préstamo)
                  └── 1 Empleado (devolución)

EventoHistorial ── referencia por (tipo, entidad_id) ──> entidad
```

- Un libro tiene muchos préstamos; un préstamo pertenece a un libro.
- Un estudiante tiene muchos préstamos; un préstamo pertenece a un estudiante.
- Un empleado registra muchos préstamos y devoluciones.
- Un evento referencia una entidad por tipo e identificador.
- La baja lógica no elimina referencias.
- La eliminación física solo se permite cuando no existen referencias históricas.
- La disponibilidad se deriva de los préstamos activos y se recalcula al cargar y tras cada operación de circulación.

## 7. Fechas y circulación

### 7.1 Fechas

- `Fecha` contiene `anio`, `mes`, `dia`.
- `FechaHora` contiene `Fecha` y `hora`, `minuto`, `segundo`.
- El parseo exige exactamente `YYYY-MM-DD`.
- Se rechazan fechas imposibles como `2025-02-29` o `2025-04-31`.
- Se acepta `2024-02-29` por ser bisiesto.
- La comparación es por año, mes y día.
- La suma y la diferencia usan aritmética civil, sin `mktime`.
- `fecha_hoy` se obtiene una sola vez por operación; en pruebas se inyecta una fecha fija.

### 7.2 Préstamo

Un préstamo es válido si:

1. El libro existe, está activo y tiene `cantidad_disponible > 0`.
2. El estudiante existe y está activo.
3. El empleado existe y está activo.
4. `fecha_prestamo` no es futura.
5. `fecha_limite >= fecha_prestamo`.
6. El estudiante no tiene otro préstamo activo del mismo libro.
7. El estudiante no alcanzó el máximo configurado de préstamos activos.
8. El descuento de disponibilidad no deja el valor por debajo de cero.

Si el préstamo es válido:

- Se crea en estado `ACTIVO`.
- Se descuenta exactamente un ejemplar disponible.
- Se registra el evento con libro, estudiante y empleado.
- La operación se completa a través del journal antes de informar éxito.

### 7.3 Devolución

Una devolución es válida si:

1. El préstamo existe.
2. El préstamo está en estado `ACTIVO`.
3. La fecha real es válida.
4. La fecha real no es anterior a `fecha_prestamo`.
5. La fecha real no es posterior a hoy.
6. El empleado existe y está activo.
7. La disponibilidad no supera la cantidad total.

Si la devolución es válida:

- El préstamo pasa a `DEVUELTO`.
- Se registran fecha real y empleado.
- Se marca `es_tardia` si la fecha real es posterior a `fecha_limite`.
- Se incrementa la disponibilidad exactamente en uno, sin superar el total.
- Se registra el evento con préstamo, fecha real y tardanza.

Si el préstamo ya está `DEVUELTO`, se rechaza sin modificar disponibilidad ni historial. La primera devolución es la única válida.

### 7.4 Vencimiento

- Un préstamo está vencido si está `ACTIVO` y `fecha_limite < hoy`.
- Los días de retraso son `hoy − fecha_limite`.
- Un préstamo `DEVUELTO` no se clasifica como vencido aunque su límite haya pasado.

### 7.5 Disponibilidad

- `cantidad_disponible` se persiste, pero es derivada.
- Se calcula como `cantidad_total − préstamos activos`.
- Se acota a `[0, cantidad_total]`.
- Se recalcula al cargar, después de un préstamo y después de una devolución.
- Si hay más préstamos activos que ejemplares, se informa la inconsistencia y se conserva el dato para revisión; no se inventan ejemplares.

## 8. Baja lógica y eliminación física

- Un libro, estudiante o empleado con historial no se borra físicamente: se marca `eliminado = true`.
- La baja lógica lo excluye de listados operativos y de operaciones nuevas.
- Las consultas históricas pueden resolver el registro y muestran su estado de baja.
- La baja con préstamos activos se rechaza.
- La eliminación física solo se permite si el registro nunca tuvo préstamos ni eventos asociados.
- La eliminación física no reduce `siguiente_id`; el identificador no se reutiliza.
- Una baja lógica genera un evento `BAJA` con la entidad y su identificador.
- La eliminación física, por definición, no tiene historial asociado; no genera un evento de auditoría y no se usa para registros con referencias.

## 9. Protección de identificadores

Esta sección desarrolla la precisión aprobada: los IDs reservados deben seguir siendo coherentes después del replay y de cualquier recuperación desde respaldos; ningún `siguiente_id` puede retroceder ni producir identificadores duplicados.

### 9.1 Invariantes

1. Cada archivo de datos tiene un `siguiente_id` en su cabecera.
2. `siguiente_id >= max(id) + 1` para todos los registros del archivo.
3. `siguiente_id` nunca disminuye.
4. Un ID asignado a un registro persistido no se reutiliza, aunque el registro se elimine físicamente.
5. El registro y el `siguiente_id` se escriben en la misma operación atómica del archivo; no pueden quedar desincronizados dentro de un archivo.
6. El journal reserva los IDs antes de mutar datos y los conserva en `ids_reservados`.
7. El journal conserva los valores mínimos que deben quedar en cada archivo en `siguiente_id_objetivo`.
8. Al cargar, se repara `siguiente_id` solo hacia arriba: `max(actual, max_id + 1)`.
9. Al restaurar un `.bak`, se repite la reparación antes de cualquier replay.
10. Si un ID reservado ya está ocupado por un registro distinto, no se renumera ni se sobrescribe: se informa un conflicto y se entra en solo lectura.

### 9.2 Reserva

Antes de escribir el journal:

1. Se lee el `siguiente_id` actual de cada archivo implicado.
2. Se calcula el ID de la entidad y el ID del evento.
3. Se comprueba que los IDs no existan en memoria.
4. Se guardan en `ids_reservados`.
5. Se calculan los valores objetivo: `max(siguiente_id_actual, id_reservado + 1)`.
6. Se escriben en `siguiente_id_objetivo`.

La reserva es válida aunque el proceso muera antes de escribir los datos: el journal `PENDIENTE` contiene todo lo necesario para completar la operación.

### 9.3 Aplicación

Al escribir cada archivo:

1. Se inserta o actualiza el registro con el ID reservado.
2. Se fija `siguiente_id = max(siguiente_id_actual, siguiente_id_objetivo, id_reservado + 1)`.
3. Se escribe el archivo completo de forma atómica.
4. El registro y el nuevo `siguiente_id` quedan en el mismo documento; no hay una escritura separada para la cabecera.

### 9.4 Replay

Al reproducir un journal `PENDIENTE`:

1. Se cargan y reparan todos los archivos.
2. Se busca el registro por el ID reservado.
3. Si no existe, se crea con ese ID y se aplica el `siguiente_id_objetivo`.
4. Si existe con el mismo contenido, se considera ya aplicado; no se duplica.
5. Si existe con contenido distinto, se informa un conflicto; no se renumera, no se sobrescribe y se entra en solo lectura.
6. Se busca el evento por su ID.
7. Si no existe, se añade con el timestamp y los datos guardados en el journal.
8. Si existe con el mismo contenido, se considera ya aplicado.
9. Si existe con contenido distinto, se informa un conflicto y se entra en solo lectura.
10. Se recalcula la disponibilidad y se marca el journal `LIMPIO`.

### 9.5 Recuperación desde respaldos

- Si el archivo principal está corrupto, se intenta el `.bak`.
- Después de restaurar el `.bak`, se repara `siguiente_id` hacia arriba antes de leer el journal.
- Si el `.bak` es anterior a la operación pendiente, el replay crea el registro con el ID reservado.
- Si el `.bak` es posterior a la operación pendiente, el replay encuentra el registro y el evento, y no los duplica.
- Si el `.bak` contiene un registro distinto con el ID reservado, se informa un conflicto; no se renumera automáticamente porque rompería referencias y auditoría.
- Si el `.bak` tiene un `siguiente_id` mayor que el actual, se conserva el mayor.

### 9.6 Casos de prueba obligatorios

| Caso | Resultado esperado |
|---|---|
| Replay dos veces la misma operación | Un solo registro y un solo evento; journal `LIMPIO` |
| Replay después de restaurar un `.bak` anterior | Registro y evento creados con los IDs reservados; `siguiente_id` no retrocede |
| Replay después de restaurar un `.bak` posterior | Registro y evento detectados; no se duplican |
| ID reservado ocupado por otro registro | Conflicto; solo lectura; sin renumeración ni sobrescritura |
| Evento con ID reservado ocupado por otro evento | Conflicto; solo lectura; sin duplicado |
| Baja física del registro con el ID máximo | `siguiente_id` se conserva; el ID no se reutiliza |
| Carga con `siguiente_id` menor que `max(id) + 1` | Se repara hacia arriba; no se pierde ningún ID |
| Respaldo manual con journal `PENDIENTE` | Se intenta el replay; si no se completa, se bloquea y se informa; no se copia un estado incompleto |

## 10. Matriz de operaciones auditables

| Operación | Archivos implicados | IDs reservados | Clave de idempotencia | Verificación en replay |
|---|---|---|---|---|
| Alta de libro/estudiante/empleado | entidad + historial | `entidad_id`, `evento_id` | `tipo:entidad:id` | Entidad ausente → crear; misma entidad → omitir; distinta → conflicto. Evento ausente → crear; mismo → omitir; distinto → conflicto |
| Modificación | entidad + historial | `entidad_id`, `evento_id` | `tipo:entidad:id` | Si la entidad ya tiene el estado objetivo → omitir; si no → aplicar; si difiere → conflicto. Evento igual → omitir |
| Baja lógica | entidad + historial | `entidad_id`, `evento_id` | `tipo:entidad:id` | Si `eliminado = true` → omitir; si no → aplicar; entidad ausente → conflicto. Evento igual → omitir |
| Préstamo | prestamos + historial + libros | `prestamo_id`, `evento_id` | `prestamo:id` | Préstamo ausente → crear; mismo libro/estudiante/fechas → omitir; distinto → conflicto. Evento igual → omitir. Recalcular disponibilidad |
| Devolución | prestamos + historial + libros | `evento_id`, `prestamo_id` existente | `devolucion:prestamo:id` | Préstamo `ACTIVO` → aplicar; `DEVUELTO` con misma fecha/empleado → omitir; `DEVUELTO` con otros datos → conflicto. Evento igual → omitir. Recalcular disponibilidad |
| Configuración | configuracion | — | — | No es auditable; guardado atómico directo, sin journal |

## 11. Trazabilidad con las especificaciones

| Capacidad | Requisitos | Escenarios | Secciones de este documento |
|---|---:|---:|---|
| `catalogo-libros` | 6 | 18 | 3.1, 5, 7.2, 7.5, 8 |
| `configuracion` | 4 | 12 | 3.6, 5 |
| `devoluciones` | 6 | 16 | 3.4, 7.3, 7.5, 10 |
| `gestion-empleados` | 6 | 17 | 3.3, 5, 8 |
| `gestion-estudiantes` | 5 | 15 | 3.2, 5, 8 |
| `historial-movimientos` | 4 | 13 | 3.5, 5.4, 8, 10 |
| `interfaz-tui` | 7 | 21 | 2 (convenciones), `arquitectura.md` sección 13 |
| `memoria-dinamica` | 5 | 15 | 2, `arquitectura.md` sección 10 |
| `persistencia-json` | 6 | 18 | 3.7, 9, 10, `persistencia.md` |
| `prestamos` | 6 | 19 | 3.4, 7.2, 7.4, 7.5, 10 |
| `reportes` | 5 | 15 | 3.1, 3.4, 7.4, 7.5 |
| `validacion-datos` | 6 | 20 | 4, 5, 9 |
| **Total** | **66** | **199** | |

## 12. Referencias

- `openspec/changes/sistema-biblioteca-c/specs/` (doce capacidades)
- `docs/architecture/arquitectura.md`
- `docs/architecture/persistencia.md`
- `docs/architecture/decisiones.md`
