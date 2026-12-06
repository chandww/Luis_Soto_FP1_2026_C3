# Persistencia, Journal y Recuperación

## 1. Propósito y alcance

Este documento define el formato de los archivos JSON, el protocolo de guardado atómico, el journal de intención de un solo registro, la recuperación tras un cierre inesperado, la protección de identificadores y las reglas de respaldo. Es documentación de diseño: no crea archivos de datos ni implementa código.

Los comportamientos exigibles están en `persistencia-json`, `historial-movimientos`, `prestamos`, `devoluciones` y `configuracion`. Este documento explica cómo se cumplen y qué límites tiene la garantía.

## 2. Ubicación de los datos

### 2.1 Ruta por defecto

La ruta por defecto es:

```text
%LOCALAPPDATA%\SistemaBiblioteca\data
```

Se obtiene con `SHGetKnownFolderPath(FOLDERID_LocalAppData)`. Si falla, se usa la variable `LOCALAPPDATA`. Si ninguna está disponible, se devuelve `ERR_CONFIGURACION` y no se escribe nada.

El directorio se crea de forma recursiva al iniciar. La ruta resuelta se muestra en la pantalla de configuración y en los mensajes de error.

### 2.2 Opción `--datos`

`--datos <ruta>` sustituye la ubicación. La forma recomendada es una ruta absoluta. Una ruta relativa explícita se resuelve contra el directorio de trabajo porque el usuario la proporcionó; el valor por defecto nunca depende del directorio de trabajo.

Las pruebas usan rutas absolutas bajo `%TEMP%` y nunca tocan `data/`.

### 2.3 Archivos

| Archivo | Tipo | Contenido |
|---|---|---|
| `libros.json` | datos | Colección `libros`, `version`, `siguiente_id` |
| `estudiantes.json` | datos | Colección `estudiantes`, `version`, `siguiente_id` |
| `empleados.json` | datos | Colección `empleados`, `version`, `siguiente_id` |
| `prestamos.json` | datos | Colección `prestamos`, `version`, `siguiente_id` |
| `historial.json` | datos | Colección `eventos`, `version`, `siguiente_id` |
| `configuracion.json` | datos | Objeto plano versionado |
| `journal.json` | control | Un registro `PENDIENTE` o `LIMPIO` |
| `journal.json.bak` | control | Estado completo anterior del journal |
| `backups/` | respaldos | Copias manuales o automáticas |

Cada archivo de datos puede tener su `.tmp` durante una escritura y su `.bak` como respaldo de la última versión válida. El journal también usa `.tmp` y `.bak`.

`journal.json` **no es una colección de datos**. Es un archivo interno de control. Los seis archivos de datos siguen siendo la fuente de verdad del negocio.

## 3. Formato de los archivos de datos

### 3.1 Cabecera común

Cada archivo de datos incluye:

```json
{
  "version": 1,
  "siguiente_id": 4,
  "libros": []
}
```

- `version`: versión del formato. Si no se puede interpretar, se rechaza la carga sin sobrescribir.
- `siguiente_id`: próximo identificador. Debe cumplir `siguiente_id >= max(id) + 1`.
- La clave de colección coincide con el nombre: `libros`, `estudiantes`, `empleados`, `prestamos`, `eventos`.

### 3.2 Ejemplo de libro

```json
{
  "version": 1,
  "siguiente_id": 2,
  "libros": [
    {
      "id": 1,
      "isbn": "9780307474728",
      "titulo": "Cien años de soledad",
      "autor": "Gabriel García Márquez",
      "editorial": "Sudamericana",
      "anio": 1967,
      "categoria": "Novela",
      "cantidad_total": 3,
      "cantidad_disponible": 2,
      "eliminado": false
    }
  ]
}
```

### 3.3 Configuración

`configuracion.json` es un objeto plano versionado:

```json
{
  "version": 1,
  "dias_prestamo": 7,
  "max_prestamos_estudiante": 3,
  "tema": "OSCURO",
  "utf8": "AUTO",
  "respaldo_automatico": true
}
```

### 3.4 Reglas de formato

- UTF-8 sin BOM.
- JSON válido y legible, con saltos de línea e indentación.
- Fechas en `YYYY-MM-DD`.
- Marcas de tiempo en `YYYY-MM-DD HH:MM:SS`.
- Números enteros sin decimales para IDs y cantidades.
- Booleanos JSON para `eliminado`, `es_tardia` y `respaldo_automatico`.
- Sin campos desconocidos que puedan interpretarse como datos; se conservan solo los campos del esquema.
- Límite de lectura: 64 MiB por archivo de datos y 64 KiB para el journal.
- Detección de BOM UTF-8 y UTF-16; un BOM inesperado se trata como formato no soportado.
- La carga valida estructura, tipos, rangos, unicidad, referencias y versión antes de habilitar operaciones.

## 4. Journal de intención

### 4.1 Propósito

El journal garantiza que toda operación auditable tenga su evento incluso si el proceso termina de forma anormal. Se escribe **antes** de mutar los datos y se marca `LIMPIO` **después** de que todos los archivos implicados estén durables.

La garantía práctica es:

> Toda operación cuya intención quedó registrada de forma durable en el journal tendrá su registro y su evento; si el proceso termina de forma anormal, el siguiente arranque la completa de forma idempotente.

Si el journal no se pudo escribir, la operación se rechaza y no se informa éxito. En ese caso no hay una operación aceptada que recuperar.

### 4.2 Estados

El journal tiene exactamente dos estados:

| Estado | Significado | Contenido |
|---|---|---|
| `PENDIENTE` | Hay una operación aceptada que debe completarse o verificarse | Registro completo con payload, evento, IDs reservados y objetivos de `siguiente_id` |
| `LIMPIO` | No hay operación pendiente | Documento mínimo con versión, estado y fecha de actualización |

El archivo puede permanecer en disco en estado `LIMPIO`; no es necesario borrarlo después de cada operación. Esto evita una carrera entre borrar y recrear y mantiene estable la entrada de directorio. El journal se crea al iniciar la aplicación, antes de la primera operación auditable, para que su entrada de directorio exista.

### 4.3 Documento `PENDIENTE`

```json
{
  "version": 1,
  "estado": "PENDIENTE",
  "tipo": "PRESTAMO",
  "creado_en": "2026-12-04 10:15:22",
  "clave": "prestamo:41",
  "ids_reservados": {
    "prestamo_id": 41,
    "evento_id": 208
  },
  "siguiente_id_objetivo": {
    "prestamos": 42,
    "historial": 209,
    "libros": 1
  },
  "payload": {
    "libro_id": 7,
    "estudiante_id": 12,
    "empleado_prestamo_id": 3,
    "fecha_prestamo": "2026-12-04",
    "fecha_limite": "2026-12-11"
  },
  "evento": {
    "id": 208,
    "timestamp": "2026-12-04 10:15:22",
    "tipo": "PRESTAMO",
    "entidad": "PRESTAMO",
    "entidad_id": 41,
    "empleado_id": 3,
    "descripcion": "Préstamo del libro 7 al estudiante 12"
  }
}
```

Reglas de validación de `PENDIENTE`:

- `version` debe ser `1`.
- `estado` debe ser exactamente `PENDIENTE`.
- `tipo` debe ser `ALTA`, `MODIFICACION`, `BAJA`, `PRESTAMO` o `DEVOLUCION`.
- `creado_en` debe ser una marca de tiempo válida.
- `clave` no puede estar vacía y debe corresponder al tipo y a los IDs.
- `ids_reservados` debe contener todos los IDs que la operación necesita, todos `> 0`.
- `siguiente_id_objetivo` debe contener los archivos implicados y valores `> 0`.
- `payload` debe contener los datos completos y normalizados de la operación.
- `evento` debe contener todos los campos del evento, con el timestamp original.
- Las referencias del payload y del evento deben ser coherentes con el tipo.
- El documento completo no puede superar 64 KiB.

### 4.4 Documento `LIMPIO`

```json
{
  "version": 1,
  "estado": "LIMPIO",
  "actualizado_en": "2026-12-04 10:15:23"
}
```

Reglas de validación de `LIMPIO`:

- `version` debe ser `1`.
- `estado` debe ser exactamente `LIMPIO`.
- `actualizado_en` debe ser una marca de tiempo válida.
- No debe contener `tipo`, `payload`, `evento`, `ids_reservados` ni `siguiente_id_objetivo`.
- Si contiene alguno de esos campos, el documento es inválido y se intenta el `.bak`.

### 4.5 Escritura atómica de cada estado

Ambos estados se escriben como un documento completo, nunca mediante edición en sitio:

1. Serializar el documento en memoria.
2. Escribir `journal.json.tmp` en el mismo directorio, en modo binario y con `FILE_FLAG_WRITE_THROUGH`.
3. Escribir todo el buffer con un bucle de `WriteFile`, comprobando escrituras parciales.
4. Ejecutar `FlushFileBuffers` sobre el temporal.
5. Cerrar el handle.
6. Reabrir el temporal y validarlo con `cJSON_ParseWithOpts`, exigiendo terminación nula.
7. Validar el esquema del estado: `PENDIENTE` completo o `LIMPIO` mínimo.
8. Copiar el journal actual a `journal.json.bak` si existe; abrir el `.bak` y ejecutar `FlushFileBuffers`.
9. Reemplazar `journal.json` con `MoveFileExW(tmp, final, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`.
10. Ante cualquier fallo, eliminar el temporal y conservar el journal anterior.

La transición `LIMPIO → PENDIENTE` y la transición `PENDIENTE → LIMPIO` son cada una un reemplazo atómico de un documento completo. Si el proceso muere durante la transición, en disco queda el estado anterior o el nuevo, nunca una mezcla.

### 4.6 Reglas de transición

- `LIMPIO → PENDIENTE` solo después de validar la operación y reservar los IDs.
- `PENDIENTE → LIMPIO` solo después de que la entidad, el historial y el derivado estén durables.
- No se acepta una nueva operación auditable mientras el journal esté `PENDIENTE`.
- No se limpia el journal antes de escribir el historial.
- No se informa éxito antes de que el journal esté `LIMPIO`.
- La configuración no usa journal porque no genera evento de auditoría; se guarda con el protocolo atómico de un solo archivo.

## 5. Protocolo de guardado

### 5.1 Orden por operación

| Operación | Orden durable |
|---|---|
| Alta, modificación o baja lógica | `journal PENDIENTE` → entidad → `historial` → `journal LIMPIO` |
| Préstamo | `journal PENDIENTE` → `prestamos` → `historial` → `libros` → `journal LIMPIO` |
| Devolución | `journal PENDIENTE` → `prestamos` → `historial` → `libros` → `journal LIMPIO` |
| Configuración | `configuracion` (sin journal) |

`libros.json` va al final porque la disponibilidad es derivada y reparable al cargar. El historial va inmediatamente después del archivo crítico para reducir la ventana de pérdida. El journal se limpia al final porque su estado `PENDIENTE` es la garantía de recuperación.

### 5.2 Secuencia detallada

1. Validar la operación en memoria.
2. Reservar los IDs y calcular los objetivos de `siguiente_id`.
3. Construir el registro `PENDIENTE` con el timestamp original.
4. Escribir el journal de forma atómica y durable.
5. Escribir el archivo de la entidad crítica.
6. Escribir `historial.json`.
7. Escribir `libros.json` si la operación es de circulación.
8. Verificar que los tres archivos son legibles y coherentes.
9. Escribir el journal `LIMPIO` de forma atómica y durable.
10. Informar éxito al usuario.

Si falla cualquiera de los pasos 5 a 8:

- El journal permanece `PENDIENTE`.
- No se borra el archivo original.
- No se informa éxito.
- La aplicación bloquea nuevas mutaciones y ofrece reintentar el replay o entrar en solo lectura.
- El siguiente arranque vuelve a intentar el replay.

Si falla el paso 9, el journal puede quedar `PENDIENTE` aunque los datos ya estén completos. El replay detecta que todo existe y solo escribe `LIMPIO`; no duplica nada.

### 5.3 Guardado atómico por archivo

Para cada archivo de datos:

1. Serializar el documento completo en memoria.
2. Escribir `archivo.json.tmp` en el mismo directorio, con `FILE_FLAG_WRITE_THROUGH`.
3. Escribir todo el buffer con un bucle de `WriteFile`.
4. Ejecutar `FlushFileBuffers`.
5. Cerrar el handle.
6. Reabrir el temporal y validarlo con cJSON, exigiendo terminación nula.
7. Copiar el original a `archivo.json.bak` si existe; abrir el `.bak` y ejecutar `FlushFileBuffers`.
8. Reemplazar con `MoveFileExW(tmp, final, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`.
9. Ante `ERROR_SHARING_VIOLATION` o `ERROR_ACCESS_DENIED`, reintentar como máximo tres veces con una espera breve.
10. Ante cualquier fallo, eliminar el temporal y conservar el original intacto.

El temporal debe estar en el mismo directorio y en el mismo volumen que el archivo final para que el reemplazo sea atómico en NTFS.

### 5.4 Sincronización en Windows

- `FILE_FLAG_WRITE_THROUGH` reduce la ventana de caché durante la escritura.
- `FlushFileBuffers` vacía los buffers del sistema a disco antes de cerrar.
- `MOVEFILE_WRITE_THROUGH` no retorna hasta que el reemplazo se ha vaciado.
- No se hace *fsync* del directorio porque Windows no lo expone de forma portable; se documenta como límite práctico.
- `CopyFileW` no garantiza por sí solo que el respaldo esté en disco; por eso se abre el `.bak` y se ejecuta `FlushFileBuffers`.
- Si el antivirus o un visor mantienen el archivo abierto, se reintenta de forma acotada y luego se informa `ERR_IO`.
- Un archivo de solo lectura no se sobrescribe automáticamente; se informa y se conserva.
- Si el disco está lleno, se conserva el original y se informa el fallo.

## 6. Arranque y recuperación

### 6.1 Secuencia de arranque

1. Resolver la ruta de datos y crearla si no existe.
2. Cargar los seis archivos de datos.
3. Si un archivo de datos no existe, crear una colección vacía válida o, para `configuracion.json`, aplicar los valores por defecto.
4. Leer con límite de tamaño y detectar BOM.
5. Parsear y validar estructura, tipos, rangos, unicidad y referencias.
6. Reparar `siguiente_id` hacia arriba: `max(actual, max_id + 1)`.
7. Si un archivo está corrupto, conservarlo con un nombre `archivo.corrupto-YYYYMMDD-HHMMSS`, intentar el `.bak` y reportar.
8. Si el `.bak` también es inválido, no borrar nada y solicitar confirmación para iniciar vacío.
9. Leer el journal.
10. Si el journal principal está corrupto, intentar `journal.json.bak`.
11. Si el journal está `PENDIENTE`, reproducirlo.
12. Si el journal está `LIMPIO`, continuar.
13. Recalcular la disponibilidad desde los préstamos activos.
14. Validar referencias y coherencia global.
15. Habilitar operaciones.

Si el journal falta pero existen datos, se crea un journal `LIMPIO` y se ejecuta la validación global. Si se detectan inconsistencias que no se pueden reparar sin una intención pendiente, se informa y se entra en solo lectura; no se inventan eventos.

### 6.2 Replay idempotente

Para un journal `PENDIENTE`:

1. Verificar el estado y el esquema del documento.
2. Verificar que los IDs reservados y los objetivos de `siguiente_id` son válidos.
3. Recargar y reparar los archivos implicados.
4. Comprobar si la entidad ya existe con el ID reservado.
5. Si no existe, crearla con los datos del payload.
6. Si existe con el mismo contenido, omitir la creación.
7. Si existe con contenido distinto, conflicto: no sobrescribir, no renumerar, solo lectura.
8. Comprobar si el evento ya existe con el ID reservado.
9. Si no existe, añadirlo con el timestamp y los datos del journal.
10. Si existe con el mismo contenido, omitir.
11. Si existe con contenido distinto, conflicto: solo lectura.
12. Aplicar `siguiente_id_objetivo` sin disminuir el valor actual.
13. Recalcular la disponibilidad si es una operación de circulación.
14. Escribir el journal `LIMPIO` de forma atómica.
15. Informar qué operación se completó.

El replay puede interrumpirse y repetirse; cada paso es idempotente. No se recalcula la fecha de la operación ni el timestamp del evento.

### 6.3 Política de conflictos

- Entidad existente con datos distintos: conflicto.
- Evento existente con datos distintos: conflicto.
- Referencia faltante que el journal no puede recrear: conflicto.
- Journal inválido y `.bak` inválido: solo lectura.
- ID reservado ocupado por otro registro: conflicto; no se renumera.
- `siguiente_id` inconsistente que no se puede reparar sin perder IDs: conflicto.
- Ante un conflicto, la aplicación permite consultar y exportar, pero no mutar hasta que el usuario resuelva o restaure un respaldo.

### 6.4 Matriz de caídas

| Punto de caída | Estado en disco | Acción al reiniciar |
|---|---|---|
| Antes de escribir `PENDIENTE` | Journal `LIMPIO` o anterior; datos intactos | La operación no fue aceptada; no hay nada que recuperar |
| Después de `PENDIENTE`, antes de la entidad | Journal `PENDIENTE` | Replay crea entidad, evento y derivado; limpia |
| Después de la entidad, antes del historial | Entidad + journal `PENDIENTE` | Replay detecta la entidad, crea el evento y el derivado; limpia |
| Después del historial, antes del derivado | Entidad + evento + journal `PENDIENTE` | Replay detecta ambos, recalcula el derivado; limpia |
| Después del derivado, antes de `LIMPIO` | Todo + journal `PENDIENTE` | Replay detecta todo, escribe `LIMPIO` |
| Durante la escritura de `LIMPIO` | `PENDIENTE` anterior o `LIMPIO` nuevo | Si es `PENDIENTE`, replay idempotente; si es `LIMPIO`, nada |
| Durante el replay | Journal `PENDIENTE` | El siguiente arranque repite; no duplica |
| Journal principal corrupto, `.bak` `PENDIENTE` | Journal `.bak` `PENDIENTE` | Se usa el `.bak` y se reproduce |
| Journal principal y `.bak` corruptos | Sin journal válido | Solo lectura; no se adivina ni se borra nada |
| Archivo de datos corrupto, `.bak` válido | Archivo corrupto en cuarentena | Se restaura el `.bak`, se reparan IDs y se reproduce el journal |
| Archivo de datos y `.bak` corruptos | Sin datos válidos | Se conserva todo y se solicita confirmación para iniciar vacío |

## 7. Protección de identificadores

### 7.1 Regla general

Ningún `siguiente_id` puede retroceder y ningún ID puede duplicarse después de un replay o de una recuperación desde respaldos.

Invariantes:

1. `siguiente_id >= max(id) + 1`.
2. `siguiente_id` nunca disminuye.
3. Un ID persistido no se reutiliza, aunque el registro se elimine físicamente.
4. El registro y el `siguiente_id` se escriben en el mismo documento atómico.
5. El journal reserva los IDs antes de mutar datos.
6. El journal guarda los valores mínimos que deben quedar en cada archivo.
7. Al cargar y al restaurar un `.bak`, se repara solo hacia arriba.
8. Un ID reservado ocupado por otro registro produce conflicto, no renumeración.

### 7.2 Reserva y aplicación

Antes de escribir `PENDIENTE`:

```text
entidad_id    = siguiente_id de la entidad
evento_id     = siguiente_id del historial
objetivo      = max(siguiente_id_actual, id_reservado + 1)
```

Al aplicar:

```text
siguiente_id = max(siguiente_id_actual, siguiente_id_objetivo, id_reservado + 1)
```

El valor nunca se reduce. Si el archivo restaurado ya tiene un `siguiente_id` mayor, se conserva el mayor.

### 7.3 Replay y respaldos

- Si el registro con el ID reservado no existe, se crea.
- Si existe con el mismo contenido, se omite.
- Si existe con contenido distinto, conflicto.
- Si el `.bak` es anterior a la operación, el replay crea el registro.
- Si el `.bak` es posterior, el replay lo detecta y no duplica.
- Si el `.bak` tiene un ID reservado ocupado por otro registro, conflicto y solo lectura.
- Si el `.bak` tiene un `siguiente_id` mayor, se conserva.
- Si el archivo se recrea vacío, se aplica el ID reservado y el objetivo.

No se renumera automáticamente porque cambiar un ID rompería préstamos, devoluciones, eventos y referencias históricas.

### 7.4 Casos obligatorios de verificación

| Caso | Resultado |
|---|---|
| Replay dos veces | Un registro, un evento, journal `LIMPIO` |
| Restaurar `.bak` anterior y reproducir | Registro y evento con IDs reservados; `siguiente_id` no retrocede |
| Restaurar `.bak` posterior y reproducir | Registro y evento detectados; sin duplicados |
| ID reservado ocupado por otro registro | Conflicto; solo lectura |
| Evento reservado ocupado por otro evento | Conflicto; solo lectura |
| Baja física del ID máximo | `siguiente_id` se conserva |
| `siguiente_id` menor que `max(id) + 1` | Se repara hacia arriba |
| Respaldo con journal `PENDIENTE` | Se intenta el replay; si no se completa, se bloquea y se informa |

## 8. Respaldo manual y automático

### 8.1 Regla de exclusión mutua

El respaldo manual solo se ejecuta cuando el journal está `LIMPIO`.

Si el journal está `PENDIENTE`:

1. Se intenta completar el replay de forma segura.
2. Si el replay termina y el journal queda `LIMPIO`, se puede continuar con el respaldo.
3. Si el replay no puede completarse, el respaldo se bloquea y se informa al usuario.
4. Nunca se copia un estado con una operación pendiente.
5. Nunca se omite el journal del respaldo.

La misma regla se aplica al respaldo automático.

### 8.2 Procedimiento

1. Bloquear mutaciones en la UI durante el respaldo.
2. Leer el journal y verificar que está `LIMPIO`.
3. Si está `PENDIENTE`, intentar el replay o abortar con un mensaje claro.
4. Crear un directorio `backups/respaldo-YYYYMMDD-HHMMSS/`.
5. Copiar los seis archivos de datos y `journal.json` en estado `LIMPIO`.
6. Validar cada copia con el mismo parser y esquema.
7. Verificar que las copias son legibles y que el journal copiado está `LIMPIO`.
8. Informar la ruta y el resultado.
9. Reanudar las mutaciones.

Si falla cualquier paso, se elimina el respaldo parcial y se conservan los originales. Un respaldo parcial no se considera válido.

### 8.3 Relación con los `.bak`

- Los `.bak` son respaldos automáticos por archivo de la última versión válida.
- El respaldo manual es una copia coherente del conjunto completo.
- El respaldo manual incluye el journal `LIMPIO` para que la restauración sea explícita.
- Restaurar un respaldo manual exige copiar los seis archivos de datos y el journal `LIMPIO`, y luego ejecutar la validación global.

## 9. Errores de lectura y escritura

| Situación | Comportamiento |
|---|---|
| Permiso denegado | Se informa `ERR_IO`; no se marca la operación como guardada; se conserva el original |
| Disco lleno | Se conserva el original; se elimina el temporal; se informa |
| Ruta inválida | Se informa y no se sobrescribe nada |
| Archivo bloqueado por otro proceso | Se reintenta de forma acotada; luego se informa |
| JSON inválido | Se conserva el archivo, se intenta el `.bak` y se reporta |
| Versión no soportada | Se rechaza la carga sin sobrescribir |
| Referencia inexistente | Se informa y no se habilitan operaciones sobre el registro inconsistente |
| Journal `PENDIENTE` no reproducible | Solo lectura; no se borra ni se adivina |
| Journal y `.bak` corruptos | Solo lectura; se conserva todo para diagnóstico |

`GetLastError` y `errno` se traducen dentro de persistencia. El resto del sistema usa `CodigoError`.

## 10. Trazabilidad con las especificaciones

### 10.1 `persistencia-json` (6 requisitos, 18 escenarios)

| Requisito | Escenarios | Sección |
|---|---:|---|
| Archivos de datos separados | 3 | 2, 3 |
| Carga inicial de datos | 3 | 6.1 |
| Guardado atómico | 3 | 5.3 |
| Recuperación ante corrupción | 3 | 6.1, 6.2 |
| Errores de lectura y escritura | 3 | 9 |
| Formato JSON versionado | 3 | 3.1, 3.4 |

### 10.2 Otras capacidades reforzadas

| Capacidad | Requisitos | Escenarios | Sección |
|---|---:|---:|---|
| `historial-movimientos` | 4 | 13 | 4, 5, 6.2, 7 |
| `prestamos` | 6 | 19 | 5.1, 5.2, 7, 8 |
| `devoluciones` | 6 | 16 | 5.1, 5.2, 7 |
| `configuracion` | 4 | 12 | 3.3, 8 |

## 11. Límites y tensiones documentadas

| ID | Tensión | Resolución |
|---|---|---|
| C-04 | Un cierre abrupto podía perder el evento de una operación ya persistida | Resuelto para operaciones journaladas con `PENDIENTE`/`LIMPIO` y replay idempotente |
| C-09 | `persistencia-json` enumera seis archivos y el journal añade un séptimo archivo | El journal es un archivo de control, no una colección; los seis archivos de datos se conservan |
| C-10 | Las especificaciones no definen el roll-forward ni el modo de solo lectura | Se documenta como semántica de recuperación en este documento y en P-11 |
| R-04a | Pérdida o corrupción del journal y su `.bak` | Respaldo manual, `.bak`, validación y solo lectura si ambos fallan |
| R-04b | Roll-forward de una operación que el usuario no vio como exitosa | Se informa al arrancar qué operación se completó |
| R-04c | Conflicto entre journal y estado recuperado | No se sobrescribe; solo lectura y diagnóstico |
| R-04d | El journal no se puede escribir | Se rechaza la operación; no se informa éxito |
| R-04e | El sistema operativo no respeta la durabilidad | `FlushFileBuffers` + `MOVEFILE_WRITE_THROUGH`; límite práctico documentado |

No se modifica ninguna especificación. Si apareciera una contradicción que exigiera cambiar una spec, el trabajo se detendría para consultarla.

## 12. Referencias

- `openspec/changes/sistema-biblioteca-c/specs/persistencia-json/spec.md`
- `openspec/changes/sistema-biblioteca-c/specs/historial-movimientos/spec.md`
- `openspec/changes/sistema-biblioteca-c/specs/prestamos/spec.md`
- `openspec/changes/sistema-biblioteca-c/specs/devoluciones/spec.md`
- `docs/architecture/modelo-datos.md`
- `docs/architecture/decisiones.md`
