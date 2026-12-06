# Arquitectura del Sistema de Gestión de Biblioteca

## 1. Propósito y alcance

Este documento describe la arquitectura aprobada para el Sistema de Gestión de Biblioteca en C. Es documentación de diseño: no contiene código funcional, no crea archivos de datos y no implementa la interfaz. Su objetivo es fijar capas, módulos, interfaces públicas, contratos de comunicación y criterios de verificación antes de iniciar la implementación.

El alcance funcional y los comportamientos exigibles están en `openspec/changes/sistema-biblioteca-c/proposal.md` y en las doce especificaciones de `specs/`. Este documento no duplica esos requisitos; explica cómo se organizará el sistema para cumplirlos.

Decisiones globales ya aprobadas:

- Lenguaje C17, sin C++ ni aplicaciones web.
- TUI nativa Win32 + ANSI/UTF-8, con modo ASCII de respaldo.
- Persistencia exclusiva en archivos JSON de texto plano.
- Memoria dinámica real para las colecciones.
- Baja lógica con auditoría; borrado físico solo si nunca hubo referencias.
- cJSON 1.7.19 vendorizado.
- Build con CMake, Ninja y CTest; análisis con GCC y Cppcheck.
- Journal de intención de un solo registro para garantizar la auditoría ante un cierre inesperado (P-11).

## 2. Principios arquitectónicos

1. **Dependencias unidireccionales.** Las capas superiores conocen a las inferiores, nunca al revés.
2. **El dominio no conoce la interfaz ni los archivos.** Las entidades y reglas no incluyen cJSON, Win32 ni funciones de E/S.
3. **La UI solo se comunica mediante la fachada `app_*`.** Las pantallas no acceden a repositorios, persistencia, journal ni archivos.
4. **Una sola fuente de verdad por dato.** El estado vive en `ContextoApp`; la UI recibe vistas de solo lectura.
5. **Errores uniformes.** Toda función que pueda fallar devuelve `bool` y recibe `Error *` como salida.
6. **Memoria centralizada.** Toda reserva y liberación pasa por `memoria.c`; las colecciones usan un `Vector` genérico.
7. **Persistencia atómica por archivo y journal de intención.** El journal se escribe antes de mutar datos y se limpia después de que todo esté durable.
8. **Trazabilidad.** Cada decisión y cada tarea se relaciona con una capacidad de OpenSpec.

## 3. Vista de capas

```text
Entrada          main
                    │
Presentación     tui, componentes, interfaz, pantallas
                    │  (solo app_*)
Aplicación       app (fachada y casos de uso)
                    │
Dominio          libro, estudiante, empleado, prestamo,
                 devolucion, historial
                    │
Utilidades       error, memoria, fechas, texto, validacion

Persistencia     json, almacenamiento, journal, configuracion
                    │
Terceros         cJSON 1.7.19
```

La persistencia depende del dominio y de las utilidades, no al revés. Los servicios de reportes dependen del dominio y de las utilidades. `app` coordina dominio, persistencia, servicios y utilidades. `main` compone la aplicación, la TUI y el enrutador.

### 3.1 Matriz de dependencias

| Capa | Módulos | Puede depender de | Tiene prohibido depender de |
|---|---|---|---|
| Utilidades | `error`, `memoria`, `fechas`, `texto`, `validacion` | Biblioteca estándar | Dominio, persistencia, UI |
| Dominio | `libro`, `estudiante`, `empleado`, `prestamo`, `devolucion`, `historial` | Utilidades | cJSON, archivos, persistencia, UI |
| Persistencia | `json`, `almacenamiento`, `journal`, `configuracion` | Dominio, utilidades, cJSON, Win32 | UI |
| Servicios | `reportes` | Dominio, utilidades | UI, persistencia, cJSON |
| Aplicación | `app` | Dominio, persistencia, servicios, utilidades | Win32 directo, cJSON directo, pantallas, TUI |
| Presentación | `tui`, `componentes`, `interfaz`, `pantallas` | `app.h`, `tui`, `componentes`, utilidades puras de formato y error | Dominio, persistencia, journal, cJSON, archivos |
| Entrada | `main` | `app`, `interfaz`, `tui` | Lógica de negocio |

**Regla de oro:** ninguna flecha de la capa de presentación apunta a dominio, persistencia o journal. La única puerta de la UI hacia los datos y los casos de uso es `app.h`.

### 3.2 Regla de aislamiento de la UI

Las pantallas pueden incluir únicamente:

- `app.h`, para tipos de vista y funciones `app_*`.
- `ui/tui.h`, `ui/componentes.h` y `ui/pantallas.h`.
- `util/fechas.h` y `util/error.h`, solo para formato y texto de error.

Las pantallas **no** pueden incluir:

- `dominio/*.h` ni manipular `LibroRepo`, `PrestamoRepo` o similares.
- `persistencia/*.h`, `journal.h`, cJSON o APIs de archivos.
- `windows.h`; el acceso a consola queda confinado a `tui.c`.

Las listas y vistas que devuelve `app_*` son instantáneas propiedad de la aplicación, válidas hasta la siguiente mutación. La UI no conserva punteros entre pantallas ni libera memoria del contexto.

## 4. Composición desde `main.c`

`main.c` es el *composition root*. No contiene reglas de negocio ni llamadas directas a cJSON, archivos o Win32.

```text
main
 ├─ tui_inicializar(&tui, &error)
 ├─ app_crear(&ctx, confirmar, &error)
 ├─ interfaz_ejecutar(ctx, &tui)
 ├─ app_destruir(ctx)
 └─ tui_finalizar(&tui)
```

Secuencia de arranque:

1. Leer argumentos (`--datos <ruta>`).
2. Inicializar la consola y la TUI.
3. Crear el contexto de aplicación: rutas, configuración, carga, reparación y replay del journal.
4. Ejecutar el enrutador de pantallas.
5. Destruir el contexto (guardado final y liberación).
6. Restaurar la consola en todas las salidas, incluidas las anticipadas.

La confirmación de recuperación de datos se pasa a `app_crear` como un callback `ConfirmarFn` implementado por la UI. La aplicación no conoce la TUI; solo invoca el callback.

## 5. Estructura definitiva de directorios

La estructura completa prevista es la siguiente. En la Etapa 2 solo se crean los documentos de `docs/architecture/`; el resto es estructura futura.

```text
Sistema_Biblioteca_C/
├─ CMakeLists.txt                         # Etapa 3
├─ CMakePresets.json                      # Etapa 3
├─ Makefile                               # Etapa 3
├─ .gitignore                             # existente
├─ README.md                              # Etapa 11
├─ src/
│  ├─ main.c                              # composición
│  ├─ app.c / app.h                       # contexto y fachada
│  ├─ dominio/
│  │  ├─ libro.c / libro.h
│  │  ├─ estudiante.c / estudiante.h
│  │  ├─ empleado.c / empleado.h
│  │  ├─ prestamo.c / prestamo.h
│  │  ├─ devolucion.c / devolucion.h
│  │  └─ historial.c / historial.h
│  ├─ persistencia/
│  │  ├─ json.c / json.h
│  │  ├─ almacenamiento.c / almacenamiento.h
│  │  ├─ journal.c / journal.h
│  │  └─ configuracion.c / configuracion.h
│  ├─ servicios/
│  │  └─ reportes.c / reportes.h
│  ├─ util/
│  │  ├─ error.c / error.h
│  │  ├─ memoria.c / memoria.h
│  │  ├─ fechas.c / fechas.h
│  │  ├─ texto.c / texto.h
│  │  └─ validacion.c / validacion.h
│  └─ ui/
│     ├─ tui.c / tui.h
│     ├─ componentes.c / componentes.h
│     ├─ interfaz.c / interfaz.h
│     ├─ pantallas.h
│     └─ pantallas/
│        ├─ pantalla_dashboard.c
│        ├─ pantalla_libros.c
│        ├─ pantalla_estudiantes.c
│        ├─ pantalla_empleados.c
│        ├─ pantalla_prestamos.c
│        ├─ pantalla_devoluciones.c
│        ├─ pantalla_historial.c
│        ├─ pantalla_reportes.c
│        └─ pantalla_configuracion.c
├─ tests/
│  ├─ main.c
│  ├─ harness.c / harness.h
│  ├─ soporte/
│  │  ├─ fixtures.c / fixtures.h
│  │  └─ tmpdir.c / tmpdir.h
│  ├─ unit/
│  │  ├─ test_memoria.c
│  │  ├─ test_fechas.c
│  │  ├─ test_texto.c
│  │  ├─ test_validacion.c
│  │  ├─ test_libro.c
│  │  ├─ test_estudiante.c
│  │  ├─ test_empleado.c
│  │  ├─ test_prestamo.c
│  │  ├─ test_devolucion.c
│  │  └─ test_historial.c
│  └─ integration/
│     ├─ test_persistencia.c
│     ├─ test_recuperacion.c
│     └─ test_flujo_completo.c
├─ third_party/cJSON/
│  ├─ cJSON.c / cJSON.h
│  └─ LICENSE                             # MIT 1.7.19
├─ data/                                  # ruta opcional para --datos; los datos por defecto viven en %LOCALAPPDATA%\SistemaBiblioteca\data
└─ docs/
   ├─ architecture/
   │  ├─ arquitectura.md                  # este documento
   │  ├─ modelo-datos.md
   │  ├─ persistencia.md
   │  ├─ decisiones.md
   │  └─ arquitectura.svg
   ├─ testing/
   │  └─ estrategia.md                    # Etapa 4
   ├─ design/                             # Etapa 3: wireframes
   └─ manual-usuario.md                   # Etapa 11
```

Criterios:

- Cabeceras co-localizadas con su `.c`; no se usa un árbol `include/` separado.
- `app.h` es la única puerta de la UI a los casos de uso.
- `journal.c` vive en persistencia y no se expone a la UI.
- cJSON queda confinado a `json.c`, `almacenamiento.c` y `journal.c`.
- `data/` no se versiona vacío; la aplicación crea el directorio de datos al iniciar.
- Los documentos de arquitectura no crean código ni datos.

## 6. Catálogo de módulos

| Módulo | Responsabilidad principal | Depende de |
|---|---|---|
| `main` | Composición, argumentos, arranque y cierre | `app`, `interfaz`, `tui` |
| `app` | Contexto, carga, fachada de casos de uso, guardado, replay y cierre | dominio, persistencia, servicios, utilidades |
| `libro` | Entidad, repositorio, CRUD, búsqueda, baja lógica y disponibilidad | memoria, validacion, texto, fechas |
| `estudiante` | Entidad, repositorio, CRUD, búsqueda y baja lógica | memoria, validacion, texto |
| `empleado` | Entidad, repositorio, CRUD, búsqueda y baja lógica | memoria, validacion, texto |
| `prestamo` | Reglas de préstamo, consultas, vencimientos y recálculo de disponibilidad | libro, estudiante, empleado, fechas |
| `devolucion` | Caso de uso de devolución, tardanza e idempotencia | prestamo, libro, empleado, historial, fechas |
| `historial` | Registro append-only, consulta y filtros | memoria, fechas |
| `json` | Serialización y deserialización de entidades y documentos | dominio, cJSON |
| `almacenamiento` | Lectura, escritura atómica, `.tmp`, `.bak`, cuarentena y rutas | json, error, Win32 |
| `journal` | Registro de intención `PENDIENTE`/`LIMPIO`, validación y replay | json, almacenamiento, error |
| `configuracion` | Valores por defecto, validación y persistencia de ajustes | json, almacenamiento |
| `reportes` | Inventario, disponibilidad, vencidos, ranking e historial | dominio |
| `error` | Códigos, estructura `Error`, textos y contexto | — |
| `memoria` | Reserva, reasignación, liberación, `Vector` y tracker | — |
| `fechas` | `Fecha`, `FechaHora`, parseo, formato, comparación y aritmética civil | — |
| `texto` | Copia segura, recorte, búsqueda y comparación ASCII case-insensitive | — |
| `validacion` | Campos, longitudes, ISBN, correo, teléfono, enteros y fechas | texto, fechas |
| `tui` | Consola Win32, VT/ANSI, búfer de celdas, teclado y presentación | Win32 |
| `componentes` | Tablas, formularios, modales, barras y mensajes | tui |
| `interfaz` | Enrutador, pila de navegación y ciclo de eventos | pantallas, app |
| `pantallas` | Dibujo y acciones de cada módulo | tui, componentes, app |

## 7. Cabeceras e interfaces públicas

| Cabecera | Tipos y funciones expuestas | Consumidores |
|---|---|---|
| `util/error.h` | `CodigoError`, `Error`, `error_definir`, `error_limpiar`, `error_texto` | Todos |
| `util/memoria.h` | `Vector`, `mem_reservar`, `mem_reasignar`, `mem_liberar`, `vector_*`, hooks de prueba | Dominio, persistencia, tests |
| `util/fechas.h` | `Fecha`, `FechaHora`, `fecha_parsear`, `fecha_formatear`, `fecha_comparar`, `fecha_sumar_dias`, `fecha_diferencia_dias`, `fecha_hoy` | Dominio, persistencia, UI |
| `util/texto.h` | `texto_copiar`, `texto_recortar`, `texto_comparar_ci`, `texto_contiene_ci` | Dominio, validación |
| `util/validacion.h` | `validar_campo`, `validar_isbn`, `validar_correo`, `validar_telefono`, `validar_entero_rango` | Dominio, app |
| `dominio/libro.h` | `Libro`, `LibroRepo`, `DatosLibro`, CRUD y consultas | app, json, reportes |
| `dominio/estudiante.h` | `Estudiante`, `EstudianteRepo`, `DatosEstudiante`, CRUD | app, json, prestamo |
| `dominio/empleado.h` | `Empleado`, `EmpleadoRepo`, `DatosEmpleado`, CRUD | app, json, prestamo |
| `dominio/prestamo.h` | `Prestamo`, `PrestamoRepo`, `EstadoPrestamo`, reglas y consultas | app, json, devolucion |
| `dominio/devolucion.h` | `devolucion_registrar`, validación de estado y tardanza | app, tests |
| `dominio/historial.h` | `EventoHistorial`, `HistorialRepo`, `historial_agregar`, filtros | app, json, devolucion |
| `persistencia/json.h` | `json_libros_a_texto`, `json_texto_a_libros`, equivalentes por entidad, `json_texto_valido` | app, almacenamiento, tests |
| `persistencia/almacenamiento.h` | `almacenamiento_cargar`, `almacenamiento_guardar`, `almacenamiento_asegurar_directorio` | app, configuracion, journal |
| `persistencia/journal.h` | `JournalEstado`, `JournalRegistro`, `journal_leer`, `journal_escribir_pendiente`, `journal_marcar_limpio`, `journal_reproducir` | app |
| `persistencia/configuracion.h` | `Configuracion`, `configuracion_por_defecto`, `configuracion_cargar`, `configuracion_guardar`, `configuracion_validar` | app, UI |
| `servicios/reportes.h` | Funciones de agregación y filas de reporte | app, pantallas |
| `app.h` | `ContextoApp` opaco, vistas de solo lectura, `app_crear`, `app_destruir`, fachada `app_*` | main, UI |
| `ui/tui.h` | `Tecla`, `Atributo`, `Tui`, `tui_inicializar`, `tui_presentar`, `tui_leer_tecla` | componentes, pantallas |
| `ui/componentes.h` | `Tabla`, `Columna`, `Formulario`, `CampoFormulario`, `Modal` | pantallas |
| `ui/interfaz.h` | `ResultadoPantalla`, `interfaz_ejecutar` | main |
| `ui/pantallas.h` | Una función `pantalla_*_ejecutar(ContextoApp *, Tui *)` por pantalla | interfaz |

### 7.1 Contratos clave

- Toda función que pueda fallar devuelve `bool` (verdadero = éxito) y recibe `Error *error` como salida.
- Ningún módulo imprime mensajes de error; solo la UI los presenta.
- `json.h` y `journal.h` no exponen tipos de cJSON.
- Las funciones de consulta devuelven punteros `const` válidos hasta la siguiente mutación del repositorio.
- La fachada `app_*` es la frontera transaccional: valida, escribe el journal, muta, guarda y revierte o bloquea si algo falla.
- `ContextoApp` es opaco para la UI. Sus repositorios solo los conoce `app.c`.

## 8. Comunicación y propiedad de datos

- Solo se incluyen cabeceras públicas; nunca se incluye un `.c`.
- No hay variables globales mutables. El estado vive en `ContextoApp`.
- `main` es propietario del contexto; `app_crear` reserva sus repositorios y `app_destruir` los libera.
- La UI recibe `ContextoApp *` y solo usa funciones `app_*`. No libera memoria del contexto.
- Las vistas devueltas por `app_*` son instantáneas; la UI no las conserva entre operaciones.
- `json_*_a_texto` devuelve un buffer reservado que el llamador libera con `mem_liberar`.
- `almacenamiento_cargar` devuelve un buffer reservado que el llamador libera.
- Los repositorios copian los datos hacia sus campos fijos; no retienen punteros a buffers temporales.
- El historial es append-only: no existe API pública para modificar o eliminar eventos.
- La UI no conoce el journal; solo `app` lo lee, lo reproduce y lo limpia.

## 9. Gestión centralizada de errores

```text
CodigoError: OK, ERR_MEMORIA, ERR_VALIDACION, ERR_NO_ENCONTRADO,
             ERR_DUPLICADO, ERR_CONFLICTO, ERR_IO, ERR_JSON,
             ERR_CONFIGURACION, ERR_UI, ERR_INTERNO

Error: { CodigoError codigo; char mensaje[256]; char campo[64];
         unsigned long sistema; }
```

Reglas:

- Toda función que pueda fallar devuelve `bool` y recibe `Error *error`.
- El llamador inicializa `Error`; el éxito deja `codigo = OK`; el fallo rellena código, mensaje y campo.
- `error_definir` copia el mensaje y el campo; no reserva memoria.
- Los errores de validación incluyen el campo afectado para que el formulario lo resalte.
- Los errores de E/S conservan `GetLastError` o `errno` en `sistema` para diagnóstico, pero muestran un mensaje comprensible.
- `errno` y `GetLastError` solo se traducen dentro de persistencia.
- `assert` se reserva para invariantes de programador en builds de prueba; nunca para errores del usuario.
- No hay estado global de error; `error_texto(CodigoError)` es infalible.

## 10. Memoria dinámica

- `memoria.h` define `Vector { void *datos; size_t longitud, capacidad, tam_elemento; }`.
- Cada repositorio encapsula un `Vector` y ofrece funciones tipadas (`libro_agregar`, `prestamo_agregar`, etc.).
- Crecimiento por duplicación con capacidad inicial 8; comprobación de `SIZE_MAX / tam_elemento` antes de reservar.
- `realloc` se hace sobre un puntero temporal; si falla, se conserva el bloque y la longitud originales.
- La baja física usa `memmove` y reduce la longitud; no deja huecos.
- Los campos de texto son buffers fijos: no hay asignaciones por campo ni copias profundas.
- En builds con `BIBLIOTECA_TESTING` se activa un registro de asignaciones (puntero, tamaño, archivo, línea), contador de bloques activos, informe de fugas e inyección de fallos cada N asignaciones.
- El tracker usa `malloc` crudo para no autorreferenciarse; las pruebas verifican que el propio tracker no filtra.
- Todas las asignaciones del proyecto pasan por `memoria.h`; se revisa por análisis estático y búsqueda de `malloc/free` fuera del módulo.

## 11. Fechas y circulación

- `Fecha { int anio, mes, dia; }` y `FechaHora { Fecha fecha; int hora, minuto, segundo; }`.
- Parseo estricto de 10 caracteres para fecha; comparación y aritmética civil sin `mktime`.
- `fecha_hoy` usa la fecha local una sola vez por operación; en pruebas se inyecta una fecha fija.
- Préstamo: fecha no futura, límite no anterior al préstamo, límite por defecto = fecha + días configurados, disponibilidad > 0, referencias activas, sin duplicado activo del mismo libro y estudiante, y respeto del máximo configurado.
- Devolución: préstamo activo, fecha entre la fecha del préstamo y hoy, empleado activo, tardanza si la fecha real supera el límite, incremento de disponibilidad sin superar el total e idempotencia.
- Vencimiento: préstamo activo con límite anterior a hoy; días de retraso = hoy − límite.
- Disponibilidad: derivada de `total − préstamos activos`, acotada a `[0, total]`, recalculada al cargar y tras cada operación de circulación.
- Estados: `ACTIVO` y `DEVUELTO`; no se permiten otras transiciones.

El detalle de campos, límites y reglas está en `modelo-datos.md`.

## 12. Persistencia y journal

Los seis archivos de datos son `libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `historial.json` y `configuracion.json`. Se guardan en `%LOCALAPPDATA%\SistemaBiblioteca\data` por defecto, o en la ruta indicada con `--datos <ruta>`.

El journal es un archivo de control, no una colección de datos: `journal.json`, con estados `PENDIENTE` y `LIMPIO`. El orden de guardado es P-06′: journal `PENDIENTE` → entidad → historial → libros (circulación) → journal `LIMPIO`. Se escribe antes de mutar datos y se marca `LIMPIO` después de que todos los archivos implicados estén durables. Al arrancar, si está `PENDIENTE`, se reproduce de forma idempotente. El archivo puede permanecer en disco; no se borra después de cada operación.

El protocolo completo, la matriz de caídas, la protección de identificadores y la regla de respaldo manual están en `persistencia.md`.

## 13. TUI Win32 + ANSI

- Inicialización: obtener handles, guardar modos/codepage/cursor originales, fijar salida UTF-8 (CP 65001), habilitar `ENABLE_VIRTUAL_TERMINAL_PROCESSING`, configurar entrada sin eco ni edición de línea, entrar al búfer alternativo y ocultar cursor.
- Restauración: `tui_finalizar` y un manejador de `SetConsoleCtrlHandler` restauran modos, cursor, codepage y búfer alternativo incluso ante salida anticipada.
- Render: búfer de celdas `{ texto[5]; atributo; }` dimensionado al área; las funciones de dibujo no tocan la consola, solo el búfer; `tui_presentar` compara y escribe solo las celdas cambiadas.
- Entrada: `ReadConsoleInputW`; se mapean flechas, Enter, Escape, Tab, Shift+Tab, Inicio, Fin, RePág, AvPág, Retroceso, Suprimir y caracteres Unicode.
- Redimensionamiento: evento de ventana actualiza tamaño y repinta; si el área es menor que 100×30 se muestra un aviso y no se dibuja una interfaz incompleta.
- Compatibilidad: detección de UTF-8/VT; si no está disponible, juego ASCII (`+ - |` en lugar de bordes Unicode) y paleta de 16 colores. El significado nunca depende solo del color.
- Componentes: tabla con columnas, selección, paginación y contador; formulario con foco, obligatorios, error por campo y cancelación con confirmación si hay cambios; modal con opción segura por defecto; barra de estado con atajos y estado de guardado.
- Pantallas: dashboard, libros, estudiantes, empleados, préstamos, devoluciones, historial, reportes y configuración, más el menú principal. Cada pantalla devuelve `PERMANECER`, `VOLVER` o `SALIR`; `interfaz` gestiona la pila de navegación.
- Aislamiento: ninguna pantalla llama a Win32, cJSON, archivos, dominio, persistencia o journal; solo a `tui`, `componentes` y `app_*`.

## 14. Pruebas, análisis estático y fugas

- Harness propio con registro de suites, macros de aserción, resumen y código de salida; `tests/main.c` acepta `--suite <nombre>` para que CTest muestre resultados granulares.
- Suites unitarias: memoria, fechas, texto, validación, libro, estudiante, empleado, préstamo, devolución e historial.
- Suites de integración: persistencia (roundtrip, archivos faltantes, corrupción, respaldo, permisos), recuperación multiarchivo, journal (estados, replay, conflictos, protección de IDs) y flujo completo libro → estudiante → empleado → préstamo → devolución → reinicio.
- Aislamiento: cada prueba usa un directorio temporal único bajo `%TEMP%`, creado por `tests/soporte/tmpdir` y eliminado al finalizar; nunca se toca `data/`.
- Determinismo: fecha actual inyectable en builds de prueba; IDs y orden de eventos controlados.
- UI: pruebas de búfer de celdas para componentes y pantallas sin consola real; checklist manual para Windows Terminal, `conhost`, UTF-8, ASCII y terminal pequeña.
- Trazabilidad: cada suite referencia los requisitos/escenarios que cubre; `docs/testing/resultados.md` registrará ID, entrada, esperado, obtenido y estado, sin resultados inventados.
- GCC C17 con `-Wall -Wextra -Wpedantic -Wshadow -Wformat=2`; `-Werror` en el preset de pruebas para el código propio, con advertencias desactivadas solo en cJSON.
- Cppcheck con `--enable=warning,style,performance,portability --inconclusive --std=c17`, excluyendo `third_party/`; objetivo CMake `analisis`.
- Tracker de memoria propio como defensa principal, con informe de cero fugas al final de cada suite e inyección de fallos de asignación.
- ASan no está disponible actualmente en este WinLibs (falta `libasan`); queda como complemento opcional, no como promesa. Valgrind no está disponible en Windows.

## 15. Trazabilidad con las capacidades

| Capacidad | Requisitos | Escenarios | Dónde se documenta |
|---|---:|---:|---|
| `catalogo-libros` | 6 | 18 | `modelo-datos.md` (entidad, disponibilidad, baja) |
| `configuracion` | 4 | 12 | `modelo-datos.md`, `persistencia.md` |
| `devoluciones` | 6 | 16 | `modelo-datos.md` (circulación e idempotencia) |
| `gestion-empleados` | 6 | 17 | `modelo-datos.md` |
| `gestion-estudiantes` | 5 | 15 | `modelo-datos.md` |
| `historial-movimientos` | 4 | 13 | `modelo-datos.md`, `persistencia.md` |
| `interfaz-tui` | 7 | 21 | Este documento, sección 13 |
| `memoria-dinamica` | 5 | 15 | Este documento, sección 10 |
| `persistencia-json` | 6 | 18 | `persistencia.md` |
| `prestamos` | 6 | 19 | `modelo-datos.md` |
| `reportes` | 5 | 15 | `modelo-datos.md`, `arquitectura.md` |
| `validacion-datos` | 6 | 20 | `modelo-datos.md` |
| **Total** | **66** | **199** | |

## 16. Referencias

- `openspec/changes/sistema-biblioteca-c/proposal.md`
- `openspec/changes/sistema-biblioteca-c/design.md`
- `openspec/changes/sistema-biblioteca-c/tasks.md`
- `docs/architecture/modelo-datos.md`
- `docs/architecture/persistencia.md`
- `docs/architecture/decisiones.md`
- `docs/architecture/arquitectura.svg`
