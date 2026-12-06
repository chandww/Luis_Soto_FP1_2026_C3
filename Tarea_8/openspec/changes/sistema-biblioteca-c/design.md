# Design

## Context

El proyecto parte de un directorio vacío en Windows 11 de 64 bits. El entorno no dispone de compilador C ni de CMake; se instaló WinLibs GCC 16.2.0 (POSIX, UCRT) con CMake 4.4.4, Ninja 1.13.2, GDB 18.1, GNU Make 4.4.1 y Cppcheck 2.22.0, sin privilegios de administrador. OpenSpec 2.3.0 se inicializó con el esquema `spec-driven` y el cambio `sistema-biblioteca-c`.

El alcance funcional y la motivación están en `proposal.md`; los comportamientos exigibles están en las especificaciones de `specs/`. Este documento explica cómo se implementarán sin duplicar esos requisitos.

Restricciones relevantes:

- Lenguaje C, sin C++ ni aplicaciones web.
- Interfaz TUI navegable por teclado.
- Persistencia exclusiva en archivos JSON de texto plano.
- Memoria dinámica real para las colecciones de registros.
- Compilación organizada con CMake y pruebas documentadas.
- Decisiones aprobadas: Win32 + ANSI como backend TUI, baja lógica con auditoría y WinLibs vía winget.

## Goals / Non-Goals

**Goals:**

- Establecer una arquitectura por capas con dependencias unidireccionales y responsabilidades claras.
- Garantizar que las reglas de negocio sean independientes de la interfaz, del formato JSON y del sistema de archivos.
- Implementar colecciones dinámicas sin límites fijos de registros, con crecimiento seguro y liberación completa.
- Persistir cada entidad en un archivo JSON separado, con guardado atómico, respaldos y recuperación.
- Garantizar que toda operación auditable aceptada conserve su evento mediante un journal de intención con replay idempotente.
- Mantener la integridad referencial y la disponibilidad de libros incluso después de un fallo de guardado.
- Diseñar una TUI profesional, consistente y operable solo con teclado, con respaldo ASCII.
- Hacer que cada requisito de las especificaciones sea verificable mediante pruebas automatizadas o manuales documentadas.
- Mantener un build reproducible con CMake, Ninja y CTest.

**Non-Goals:**

- Autenticación, roles, contraseñas o sesiones de usuario.
- Acceso concurrente multiusuario o sincronización en red.
- Seguimiento individual por código de barras de cada ejemplar.
- Cálculo de multas económicas.
- Base de datos relacional o servidor.
- Interfaz gráfica de escritorio, web o móvil.
- Importación/exportación masiva desde formatos externos.
- Purga física automática del historial.

## Decisions

### 1. Arquitectura por capas con dependencias unidireccionales

**Decisión:** organizar el código en capas: presentación (TUI y pantallas), aplicación (orquestación y ciclo de vida), dominio/casos de uso (entidades, repositorios y reglas), persistencia (JSON y archivos) y utilidades (memoria, fechas, validación, texto).

**Regla de dependencia:** la presentación depende de los casos de uso; los casos de uso dependen del dominio y de las utilidades; la persistencia depende del dominio y de cJSON; el dominio no depende de la TUI, de cJSON ni de archivos. `app.c` es el único componente que coordina carga, guardado y cierre.

**Alternativas consideradas:**

- *Todo en `main.c`*: descartado por falta de mantenibilidad y dificultad para probar.
- *Repositorios que se guarden solos*: descartado porque mezcla reglas de negocio con E/S y complica las pruebas.
- *UI que lea JSON directamente*: descartado porque impide separar presentación y persistencia.

**Consecuencia:** las pruebas de dominio pueden ejecutarse sin terminal y sin archivos reales; la TUI puede probarse con un backend simulado.

### 2. Colecciones dinámicas con campos escalares de tamaño fijo

**Decisión:** cada entidad se almacena en una colección dinámica con puntero, longitud y capacidad. La capacidad crece por duplicación cuando se agota. Los campos escalares de texto usan buffers de tamaño fijo validado; las colecciones de registros no tienen límite fijo.

**Justificación:** el requisito de memoria dinámica se cumple donde el número de elementos es ilimitado. Los buffers fijos para campos evitan miles de asignaciones pequeñas, fugas por cadenas y problemas de propiedad, y permiten validar longitudes máximas antes de copiar.

**Alternativas consideradas:**

- *Arreglos estáticos de registros*: prohibido por el enunciado.
- *Cadenas dinámicas para cada campo*: mayor flexibilidad, pero multiplica asignaciones, copias profundas y puntos de fuga; se descarta para el alcance académico.
- *Listas enlazadas*: válidas, pero con peor localidad de caché y sin ventaja para este volumen; se prefiere un arreglo dinámico.

**Consecuencia:** las operaciones de alta, baja y modificación deben validar que el texto quepa en el campo antes de copiarlo. La baja física de un elemento intermedio se implementa moviendo los elementos posteriores.

### 3. Módulo centralizado de memoria con modo de depuración

**Decisión:** centralizar reserva, reserva inicializada, reasignación, liberación y crecimiento de colecciones en `memoria.c`. En compilaciones de prueba se habilita un registro de asignaciones con archivo, línea y tamaño, además de un contador de bloques activos y un informe de fugas.

**Justificación:** evita duplicar comprobaciones de `NULL`, permite detectar desbordamientos de tamaño, facilita las pruebas de fallo de asignación y hace visible el cumplimiento del requisito de memoria.

**Alternativas consideradas:**

- *Llamar directamente a `malloc`/`free` en cada módulo*: descartado por dispersión y riesgo de olvidar comprobaciones.
- *Solo AddressSanitizer*: útil, pero su disponibilidad en MinGW no está garantizada; se usa como complemento, no como única defensa.

**Consecuencia:** las funciones de memoria devuelven un estado explícito y no pierden el puntero original cuando `realloc` falla. Las pruebas pueden inyectar fallos de asignación en builds de prueba.

### 4. Fechas como estructura civil

**Decisión:** representar las fechas con una estructura de año, mes y día; validar estrictamente `YYYY-MM-DD`; comparar y sumar días mediante aritmética civil, sin depender de las normalizaciones de `mktime`.

**Justificación:** `mktime` puede aceptar o normalizar fechas imposibles; el requisito exige rechazar `2023-02-29`, `2025-04-31` y formatos incorrectos. La aritmética civil también evita ambigüedades de zona horaria y cambios de horario.

**Alternativas consideradas:**

- *`time_t` y `mktime` para todo*: descartado por normalización silenciosa y dependencia de zona horaria.
- *Biblioteca externa de fechas*: descartado para mantener el proyecto autocontenido.

**Consecuencia:** se implementan funciones de parseo, formato, comparación, suma de días, diferencia de días y obtención de la fecha local actual. Los años bisiestos se validan con la regla gregoriana.

### 5. Identificadores monotónicos persistidos

**Decisión:** cada archivo de entidad incluye `siguiente_id`. El identificador se asigna al crear y nunca se reutiliza, incluso si el registro se elimina o se da de baja.

**Justificación:** evita colisiones con historial y referencias antiguas; simplifica la auditoría y la recuperación.

**Alternativas consideradas:**

- *Calcular `max(id) + 1` al cargar*: reutiliza identificadores tras eliminar el máximo y puede confundir referencias históricas.
- *UUID*: más complejo de mostrar y de escribir en una TUI académica.

**Consecuencia:** al cargar se repara `siguiente_id` si es menor o igual al máximo identificador encontrado. El journal reserva los IDs antes de mutar datos y conserva los valores objetivo, de modo que una recuperación desde `.bak` o un replay nunca reutilizan un identificador (ver decisión 15).

### 6. Baja lógica con auditoría

**Decisión:** un libro, estudiante o empleado con historial no se borra físicamente; se marca como dado de baja y se excluye de listados operativos y operaciones nuevas. Si nunca tuvo referencias, se permite la eliminación física. Una baja con préstamos activos se rechaza.

**Justificación:** conserva la integridad de préstamos e historial y cumple el requisito de eliminar solo cuando no existan dependencias activas. El usuario percibe que el registro desaparece, pero la auditoría permanece.

**Alternativas consideradas:**

- *Borrado físico siempre*: rompe referencias y deja historial huérfano.
- *Bloquear cualquier baja si existe historial*: demasiado restrictivo; impide depurar el catálogo.

**Consecuencia:** las consultas operativas filtran `eliminado = false`; las consultas históricas pueden resolver el registro. Las referencias a registros dados de baja se muestran como tales.

### 7. Disponibilidad derivada y reparada al cargar

**Decisión:** `cantidad_disponible` se persiste en el libro, pero se considera un valor derivado de `cantidad_total - préstamos activos`. Al cargar, después de un préstamo y después de una devolución, se recalcula y se corrige cualquier desviación.

**Justificación:** si un guardado de libros falla después de guardar préstamos, o viceversa, el sistema se recupera al reiniciar sin intervención manual. Reduce la necesidad de transacciones atómicas entre archivos.

**Alternativas consideradas:**

- *Confiar solo en el valor persistido*: una desincronización deja disponibilidad incorrecta de forma permanente.
- *Journal de intención para la relación entidad-evento*: no sustituye el recálculo de disponibilidad, pero cierra el hueco de auditoría; se adopta en la decisión 15.

**Consecuencia:** la disponibilidad se acota entre cero y el total. Si hay más préstamos activos que ejemplares, se informa la inconsistencia y se conserva el dato para revisión. El journal no elimina el recálculo: ambos mecanismos son complementarios.

### 8. Persistencia JSON separada con guardado atómico

**Decisión:** usar seis archivos JSON independientes: `libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `historial.json` y `configuracion.json`. Cada guardado escribe un temporal, lo valida, respalda el original y reemplaza de forma atómica. La atomicidad entre archivos se garantiza con el journal de intención de la decisión 15: el journal se escribe antes de mutar datos y se limpia después de que todos los archivos implicados estén durables.

**Protocolo:**

1. Serializar en memoria.
2. Escribir `archivo.json.tmp` en el mismo directorio.
3. Vaciar buffers y sincronizar con disco.
4. Reabrir el temporal y validarlo con el parser JSON.
5. Copiar el original a `archivo.json.bak` si existe.
6. Reemplazar el original con una operación de renombrado atómica.
7. Si falla cualquier paso, conservar el original y reportar el error.

**Justificación:** evita dejar un archivo truncado o a medio escribir; el respaldo permite recuperarse de corrupción. Los archivos separados cumplen el requisito y facilitan la inspección manual.

**Alternativas consideradas:**

- *Un único JSON gigante*: incumple la organización solicitada y aumenta el impacto de una corrupción.
- *Escritura directa sobre el archivo*: puede destruir datos si el proceso falla.
- *Base de datos embebida*: prohibida por el enunciado.

**Consecuencia:** cada archivo tiene versión de formato, `siguiente_id` y su colección. La carga valida estructura, tipos, rangos, unicidad y referencias. Un archivo corrupto se conserva con marca temporal y se intenta el respaldo. El journal (`journal.json`) es un archivo de control, no una colección de datos: no se versiona con los datos y la UI no lo conoce.

### 9. cJSON vendorizado

**Decisión:** usar cJSON 1.7.19, compilado dentro del proyecto en `third_party/cJSON`, con su licencia MIT.

**Justificación:** es un parser pequeño, maduro y ampliamente usado; evita implementar y mantener un parser JSON propio, reduce el riesgo de errores de seguridad y cumple el requisito de JSON de texto plano.

**Alternativas consideradas:**

- *Parser propio*: alto riesgo de errores en escapes, Unicode, números y anidamiento.
- *json-c*: requiere una dependencia de build adicional y no aporta ventajas para este tamaño.

**Consecuencia:** la lógica de negocio no conoce cJSON; solo `json.c` y `almacenamiento.c` lo utilizan.

### 10. TUI nativa Win32 + ANSI

**Decisión:** implementar la TUI sobre la consola de Windows con salida ANSI/VT y entrada por teclado, usando UTF-8 cuando esté disponible y un modo ASCII de respaldo. La interfaz se dibuja en el búfer alternativo, con cursor oculto y repintado controlado.

**Justificación:** no añade dependencias externas, permite controlar colores, bordes y Unicode, y funciona en Windows Terminal y en el `conhost` moderno. La alternativa curses añade código de terceros y complejidad de integración.

**Alternativas consideradas:**

- *PDCursesMod 4.5.4*: viable y madura, pero con más dependencia, configuración de build y particularidades de Unicode.
- *ncurses*: no es nativa en Windows y requeriría MSYS2/Cygwin.
- *TUI ASCII mínima*: más simple, pero no cumple el nivel visual esperado.

**Consecuencia:** `tui.c` aísla la inicialización, el tamaño, el color, el cursor, la lectura de teclas y el repintado. Las pantallas no llaman directamente a la API de consola. Si la terminal es demasiado pequeña o no soporta UTF-8, se informa o se cambia a ASCII.

### 11. Separación entre enrutador, pantallas y componentes

**Decisión:** `interfaz.c` administra el ciclo de eventos y la navegación; cada `pantalla_*.c` implementa el dibujo y las acciones de un módulo; `tui.c` ofrece primitivas de dibujo e entrada. Los formularios y modales son componentes reutilizables.

**Justificación:** mantiene archivos pequeños, evita un `interfaz.c` monolítico y permite probar la lógica de presentación sin duplicar el manejo de teclado.

**Alternativas consideradas:**

- *Una sola pantalla gigante con `switch`*: difícil de mantener y de probar.
- *Framework TUI externo*: dependencia innecesaria para el alcance.

**Consecuencia:** cada pantalla recibe el contexto de la aplicación y devuelve una acción de navegación; no accede directamente a cJSON ni al sistema de archivos.

### 12. Configuración centralizada y validada

**Decisión:** almacenar en `configuracion.json` los días de préstamo por defecto, el máximo de préstamos activos por estudiante, el tema, el modo de caracteres y el respaldo automático. Los valores por defecto son 7 días, 3 préstamos, tema oscuro, UTF-8 automático y respaldo automático activo.

**Justificación:** el menú de configuración debe tener efecto real y persistente; los valores por defecto permiten operar sin configuración previa.

**Alternativas consideradas:**

- *Configuración solo en memoria*: se perdería al cerrar.
- *Configuración por variables de entorno*: menos visible para el usuario de una TUI.

**Consecuencia:** todo cambio se valida antes de aplicarse; si el guardado falla, se conserva la configuración anterior.

### 13. Build con CMake, Ninja y CTest

**Decisión:** CMake como sistema principal, Ninja como generador por defecto y CTest para la suite. Se añade un `Makefile` delgado como alternativa. El código se compila como C17 con `-Wall -Wextra -Wpedantic`, y se define una opción para AddressSanitizer.

**Justificación:** CMake es multiplataforma, organiza bibliotecas y pruebas, y permite un build reproducible. Ninja es rápido y ya está incluido en WinLibs.

**Alternativas consideradas:**

- *Solo Makefile*: suficiente en MinGW, pero menos portable y con peor integración de pruebas.
- *Solo CMake*: correcto, pero el Makefile solicitado como alternativa mejora la ergonomía académica.

**Consecuencia:** se separan los objetivos `biblioteca_core` (dominio, persistencia, servicios y utilidades), `biblioteca` (ejecutable) y `biblioteca_tests`. Las pruebas usan directorios temporales y no tocan `data/`.

### 14. Estrategia de pruebas y análisis

**Decisión:** usar un harness propio de pruebas en C, con casos unitarios y de integración, ejecutados por CTest. Complementar con un tracker de memoria en builds de prueba, inyección de fallos de asignación, AddressSanitizer cuando funcione en MinGW y Cppcheck para análisis estático.

**Justificación:** Valgrind no está disponible en Windows; el tracker propio garantiza evidencia de fugas incluso si ASan falla. El harness propio evita una dependencia adicional.

**Alternativas consideradas:**

- *Unity/CMocka*: útiles, pero innecesarios para el tamaño del proyecto.
- *Solo pruebas manuales*: insuficiente para memoria, fechas y persistencia.

**Consecuencia:** cada caso tendrá identificador, datos de entrada, resultado esperado, resultado obtenido y estado. Ninguna tarea se marcará completa sin ejecución reproducible.

### 15. Journal transaccional de un solo registro

**Decisión:** adoptar un journal de intención con dos estados, `PENDIENTE` y `LIMPIO`, en `<datos>/journal.json`. Antes de mutar cualquier archivo de datos se escribe de forma durable un registro `PENDIENTE` con el payload normalizado, el evento completo, los IDs reservados y los objetivos de `siguiente_id`. Después de que la entidad, el historial y el derivado estén durables se escribe `LIMPIO`. El archivo puede permanecer en disco; no se borra tras cada operación.

**Orden (P-06′):** `journal PENDIENTE` → entidad → `historial` → `libros` (circulación) → `journal LIMPIO`. La configuración no usa journal porque no genera evento.

**Recuperación:** al arrancar, un `PENDIENTE` se reproduce en modo *roll-forward* e idempotente. Si la entidad o el evento ya existen con el mismo contenido, se omiten; si difieren, se informa un conflicto y se entra en solo lectura. Las fechas y timestamps se toman del journal y no se recalculan. Un journal `PENDIENTE` o un conflicto bloquea nuevas mutaciones y el respaldo manual.

**Justificación:** cierra el hueco C-04 para los cinco tipos de evento (alta, modificación, baja lógica, préstamo y devolución) sin convertir el historial en fuente de verdad ni rediseñar las entidades. Los seis archivos siguen siendo la fuente de verdad; el journal es un archivo de control.

**Alternativas consideradas:**

- *Guardado secuencial sin journal*: simple, pero no recupera eventos de CRUD.
- *Ledger como fuente de verdad con proyecciones y snapshots*: más robusto en teoría, sobredimensionado para este alcance y en tensión con `persistencia-json` e `historial-movimientos`.

**Consecuencia:** se añade el módulo `persistencia/journal.c/.h`, el archivo de control `journal.json` con `.tmp` y `.bak`, el replay al arrancar, la protección de IDs y pruebas de inyección de fallos. Se documentan los riesgos residuales R-04a a R-04e. El detalle completo está en `docs/architecture/decisiones.md` (P-11) y en `docs/architecture/persistencia.md`.

## Estructura de módulos

| Módulo | Responsabilidad | Depende de |
|---|---|---|
| `main.c` | Punto de entrada y argumentos de línea de comandos | `app.c` |
| `app.c` | Contexto, arranque, carga, guardado, replay del journal, cierre | dominio, persistencia, servicios, utilidades |
| `libro.c` | Entidad, repositorio y operaciones del catálogo | memoria, validación, fechas |
| `estudiante.c` | Entidad, repositorio y operaciones de estudiantes | memoria, validación |
| `empleado.c` | Entidad, repositorio y operaciones de empleados | memoria, validación |
| `prestamo.c` | Entidad, repositorio y reglas de préstamos | libro, estudiante, empleado, fechas |
| `devolucion.c` | Caso de uso de devolución y tardanza | prestamo, historial, fechas |
| `historial.c` | Registro append-only de eventos | memoria, fechas |
| `memoria.c` | Reserva, crecimiento, liberación y diagnóstico | biblioteca estándar |
| `fechas.c` | Parseo, formato, comparación y aritmética civil | biblioteca estándar |
| `validacion.c` | Validación de campos, ISBN, correo, teléfono y unicidad | texto, fechas |
| `texto.c` | Copia segura, recorte, comparación y búsqueda | biblioteca estándar |
| `json.c` | Serialización y deserialización de entidades | cJSON, dominio |
| `almacenamiento.c` | Archivos temporales, respaldos, reemplazo y recuperación | json, plataforma |
| `journal.c` | Registro `PENDIENTE`/`LIMPIO`, validación, replay y protección de IDs | json, almacenamiento, error |
| `configuracion.c` | Carga, validación y guardado de ajustes | json, almacenamiento |
| `reportes.c` | Consultas agregadas y rankings | repositorios |
| `tui.c` | Inicialización de consola, dibujo, color y teclado | plataforma |
| `interfaz.c` | Enrutador y ciclo de eventos | pantallas, app |
| `pantalla_*.c` | Dibujo y acciones de cada módulo | tui, casos de uso |

## Modelo de datos

### Entidades

| Entidad | Campos | Invariantes |
|---|---|---|
| Libro | `id`, `isbn`, `titulo`, `autor`, `editorial`, `anio`, `categoria`, `cantidad_total`, `cantidad_disponible`, `eliminado` | `id > 0`; ISBN único; `1 <= anio <= año actual`; `1 <= total <= 9999`; `0 <= disponible <= total` |
| Estudiante | `id`, `matricula`, `nombre`, `carrera`, `correo`, `telefono`, `eliminado` | `id > 0`; matrícula única; correo y teléfono válidos |
| Empleado | `id`, `nombre`, `cedula`, `cargo`, `correo`, `telefono`, `eliminado` | `id > 0`; cédula única; correo y teléfono válidos |
| Prestamo | `id`, `libro_id`, `estudiante_id`, `empleado_prestamo_id`, `fecha_prestamo`, `fecha_limite`, `estado`, `fecha_devolucion`, `empleado_devolucion_id`, `es_tardia` | `id > 0`; referencias existentes; `fecha_limite >= fecha_prestamo`; estado `ACTIVO` o `DEVUELTO`; devolución solo si está devuelto |
| EventoHistorial | `id`, `timestamp`, `tipo`, `entidad`, `entidad_id`, `empleado_id`, `descripcion` | `id > 0`; timestamp válido; append-only |
| Configuracion | `dias_prestamo`, `max_prestamos_estudiante`, `tema`, `utf8`, `respaldo_automatico` | Rangos validados; valores por defecto si falta el archivo |

### Relaciones

- Un libro tiene muchos préstamos; un préstamo pertenece a un libro.
- Un estudiante tiene muchos préstamos; un préstamo pertenece a un estudiante.
- Un empleado registra muchos préstamos y devoluciones; cada préstamo y devolución referencia al empleado responsable.
- Un evento de historial referencia una entidad por tipo e identificador; la referencia puede apuntar a un registro dado de baja.
- La baja lógica no elimina referencias; la eliminación física solo se permite cuando no existen referencias históricas.

### Formato JSON

```json
{
  "version": 1,
  "siguiente_id": 4,
  "libros": [
    {
      "id": 1,
      "isbn": "978-0307474728",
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

Cada archivo usa una clave de colección coherente con su nombre: `libros`, `estudiantes`, `empleados`, `prestamos`, `eventos`. La configuración es un objeto plano versionado.

## Persistencia y recuperación

### Carga

1. Verificar que el directorio de datos exista; crearlo si falta.
2. Para cada archivo: si no existe, crear una colección vacía válida.
3. Leer con límite de tamaño y detectar BOM.
4. Parsear y validar tipos, rangos y campos obligatorios.
5. Validar unicidad de identificadores y claves naturales.
6. Validar referencias entre archivos.
7. Recalcular disponibilidad desde préstamos activos.
8. Si hay corrupción estructural: conservar el archivo con marca temporal, intentar `.bak` y reportar.
9. Si el respaldo también falla: no borrar nada; solicitar confirmación para iniciar vacío.
10. Leer `journal.json`; si el principal está corrupto, intentar `journal.json.bak`.
11. Si el journal está `PENDIENTE`, reproducirlo de forma idempotente antes de habilitar operaciones.
12. Si el journal no se puede reproducir o hay conflicto, entrar en solo lectura y mostrar el diagnóstico.

### Guardado

- El guardado se realiza después de cada operación que modifica datos y al cerrar.
- Toda operación auditable escribe primero el journal `PENDIENTE`, luego los archivos de datos y al final el journal `LIMPIO`.
- Se serializa en memoria, se escribe un temporal, se valida, se respalda el original y se reemplaza.
- Si el guardado de una operación crítica falla, el journal permanece `PENDIENTE`, la operación no se informa como exitosa y las mutaciones quedan bloqueadas hasta el replay.
- La disponibilidad se recalcula después de préstamos y devoluciones.
- El historial se guarda como registro append-only; su evento se completa mediante el journal si la escritura se interrumpe.

### Recuperación de fallos multiarchivo

El journal de intención (`journal.json`) se escribe antes de cualquier dato y se marca `LIMPIO` después de que todos los archivos implicados estén durables. Si el proceso termina entre dos reemplazos, al reiniciar se reproduce el registro `PENDIENTE` de forma idempotente: se crea lo que falte, se verifica lo que ya exista y se detecta cualquier conflicto sin sobrescribir datos. Las fechas y timestamps se toman del journal; no se recalculan.

La disponibilidad derivada sigue siendo una segunda red de seguridad para `libros.json`: se recalcula al cargar desde los préstamos activos. El journal cubre la relación entidad → evento, que es el hueco que la disponibilidad no puede reparar. Un conflicto o un journal no reproducible deja la aplicación en solo lectura. Los riesgos residuales R-04a a R-04e se documentan en `docs/architecture/persistencia.md`.

## Estrategia de memoria

- Cada colección tiene `datos`, `longitud` y `capacidad`.
- La capacidad inicial puede ser cero; el primer alta reserva una capacidad mínima.
- El crecimiento duplica la capacidad, con comprobación de desbordamiento.
- `realloc` se usa con un puntero temporal; si falla, se conserva el original.
- La baja física mueve los elementos posteriores y reduce la longitud; no deja huecos.
- La liberación de una colección libera el bloque y deja el puntero en `NULL`.
- En modo de prueba se registran asignaciones y se puede simular un fallo.
- Las pruebas verifican crecimiento, reducción, liberación y cero fugas.

## Estrategia de fechas

- Parseo estricto de exactamente 10 caracteres con separadores `-`.
- Validación de mes, día y año; años bisiestos según la regla gregoriana.
- Comparación por año, mes y día.
- Suma y diferencia mediante días civiles, sin `mktime`.
- Obtención de la fecha local actual una sola vez por operación.
- Préstamo: fecha no futura y límite no anterior al préstamo.
- Devolución: fecha entre la fecha del préstamo y hoy.
- Vencimiento: préstamo activo con límite anterior a hoy.

## Estrategia de interfaz

- Área mínima de 100×30; aviso si es menor.
- Barra superior con título, ruta y fecha/hora.
- Contenido con tablas, formularios y modales.
- Barra inferior con atajos contextuales y estado de guardado.
- Navegación por flechas, Enter, Escape, Tab, Inicio, Fin y página.
- Colores con texto redundante; modo ASCII si UTF-8 no está disponible.
- Pantallas: dashboard, libros, estudiantes, empleados, préstamos, devoluciones, historial, reportes y configuración.
- El asistente de préstamo guía la selección de estudiante, libro, fechas y responsable.
- Las operaciones destructivas usan confirmación con opción segura por defecto.

## Verificación

| Nivel | Qué comprueba | Herramienta |
|---|---|---|
| Unitario | Fechas, memoria, validación, texto, entidades | Harness propio |
| Persistencia | Roundtrip, corrupción, respaldo, permisos | Pruebas con directorios temporales |
| Integración | Alta de libro/estudiante/empleado, préstamo, devolución, reinicio | Suite de integración |
| Memoria | Crecimiento, liberación, fugas, fallo de asignación | Tracker + ASan si está disponible |
| Estático | Advertencias y patrones peligrosos | GCC `-Wall -Wextra -Wpedantic` + Cppcheck |
| Manual | Navegación, legibilidad, ASCII, terminal pequeña | Checklist documentado |

## Risks / Trade-offs

| Riesgo | Mitigación |
|---|---|
| MinGW con ASan puede no funcionar de forma fiable | Tracker de memoria propio siempre activo en pruebas; ASan como complemento |
| La consola puede no soportar UTF-8 o colores | Modo ASCII y paleta de 16 colores; aviso de terminal pequeña |
| Un fallo entre guardados deja disponibilidad desincronizada | Disponibilidad derivada y recalculada al cargar; journal para la relación entidad-evento; respaldos |
| La baja lógica conserva datos que el usuario espera borrar | Se documenta la política; el registro desaparece de listados y operaciones |
| Los buffers fijos limitan la longitud de textos | Límites definidos y validados; suficiente para el dominio bibliotecario |
| El journal puede perderse o corromperse junto con su `.bak` | Respaldo manual, validación y modo de solo lectura si ambos fallan (R-04a) |
| Un replay completa una operación que el usuario no vio como exitosa | Se informa al arrancar qué operación se completó y se permite revisarla (R-04b) |
| Conflicto entre el journal y el estado recuperado desde `.bak` | No se sobrescribe; solo lectura y diagnóstico (R-04c) |
| El journal no se puede escribir | Se rechaza la operación; no se informa éxito; se conserva el estado anterior (R-04d) |
| El disco o el sistema operativo no respetan la durabilidad | `FlushFileBuffers` + `MOVEFILE_WRITE_THROUGH`; límite práctico documentado (R-04e) |
| El proyecto puede crecer demasiado en una sola etapa | Implementación por etapas con aprobación y pruebas por etapa |
| La suite manual de TUI es costosa | Checklist acotado y pruebas de componentes de presentación |

## Migration Plan

El proyecto es nuevo y no tiene datos previos. La adopción se hará por etapas:

1. Especificaciones y diseño aprobados.
2. Núcleo de memoria, fechas y validación con pruebas.
3. Persistencia JSON con respaldos, journal transaccional y recuperación.
4. Entidades y CRUD.
5. Préstamos, devoluciones e historial.
6. TUI y navegación.
7. Reportes y configuración.
8. QA, documentación y entrega.

No hay estrategia de rollback de datos de producción porque no existen datos previos. Para el desarrollo, cada etapa se valida antes de avanzar y los archivos de datos de ejemplo se regeneran desde cero si es necesario.

## Open Questions

Ninguna pregunta abierta que afecte el alcance, las especificaciones o el desglose de tareas. Los valores por defecto de configuración y la política de baja lógica ya están decididos y documentados.
