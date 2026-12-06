# Proposal

## Why

El proyecto requiere un sistema académico de gestión de biblioteca, completamente funcional en C, que sustituya el control manual de libros, personas y circulación por una aplicación estable, modular y persistente. La planificación debe quedar formalizada antes de escribir código para asegurar trazabilidad, criterios de aceptación verificables y una arquitectura mantenible.

## What Changes

- Se incorpora una aplicación de consola con interfaz TUI navegable por teclado, construida sobre Win32 + ANSI, con modo de respaldo ASCII.
- Se agrega gestión completa de libros, estudiantes, empleados, préstamos, devoluciones, historial, reportes y configuración.
- Se implementan colecciones dinámicas con `malloc`, `calloc`, `realloc` y `free`, crecimiento por capacidad y liberación centralizada.
- Se implementa persistencia en archivos JSON separados bajo `%LOCALAPPDATA%\SistemaBiblioteca\data` (o `--datos <ruta>`), con guardado atómico, validación, respaldos y recuperación ante corrupción.
- Se implementa un journal transaccional de un solo registro (`journal.json`) con estados `PENDIENTE` y `LIMPIO`, replay idempotente al arrancar y protección de identificadores, para que toda operación aceptada conserve su evento de auditoría ante un cierre inesperado.
- Se implementa una política de baja lógica con auditoría: los registros con historial se ocultan de las operaciones nuevas sin romper referencias; solo se eliminan físicamente cuando nunca tuvieron uso.
- Se implementan validaciones estrictas de datos y fechas, incluida la detección de años bisiestos, fechas imposibles, préstamos vencidos y devoluciones duplicadas.
- Se agrega una estrategia de pruebas unitarias, de integración, de memoria y de persistencia, con resultados documentados y sin marcar tareas como completadas sin evidencia.
- No se modifica ni se elimina ninguna funcionalidad existente porque el proyecto parte de un directorio vacío.
- **BREAKING**: no aplica; no existe una versión anterior del sistema.

## Capabilities

### New Capabilities

- `catalogo-libros`: registro, consulta, búsqueda, modificación, baja lógica y control de disponibilidad de libros.
- `gestion-estudiantes`: registro, consulta, búsqueda, modificación y baja lógica de estudiantes.
- `gestion-empleados`: registro, consulta, búsqueda, modificación y baja lógica de empleados responsables de préstamos y devoluciones.
- `prestamos`: registro y consulta de préstamos, reglas de disponibilidad, límites por estudiante, prevención de duplicados y control de vencimientos.
- `devoluciones`: registro de devoluciones, detección de tardanzas, actualización de disponibilidad e idempotencia.
- `historial-movimientos`: auditoría append-only de altas, cambios, bajas, préstamos y devoluciones.
- `persistencia-json`: carga y guardado en archivos JSON independientes, con validación, respaldo y recuperación.
- `interfaz-tui`: pantallas, menús, tablas, formularios, modales y navegación por teclado.
- `memoria-dinamica`: administración de colecciones con memoria dinámica, comprobación de errores y prevención de fugas.
- `validacion-datos`: validación de campos, identificadores, ISBN, correos, teléfonos y fechas.
- `reportes`: consultas agregadas de inventario, disponibilidad, préstamos activos, vencidos e historial.
- `configuracion`: parámetros del sistema, preferencias de interfaz y respaldos manuales.

### Modified Capabilities

- Ninguna. No existen capacidades previas en el proyecto.

## Impact

- **Código:** se crearán los módulos de dominio, persistencia, servicios, utilidades y UI descritos en la arquitectura aprobada.
- **Datos:** se crearán seis archivos de datos (`libros.json`, `estudiantes.json`, `empleados.json`, `prestamos.json`, `historial.json` y `configuracion.json`) y un archivo interno de control (`journal.json`), no versionados, bajo la ruta de datos configurada.
- **Dependencias:** WinLibs GCC 16.2.0 con CMake 4.4.4 y Ninja 1.13.2 para compilación; cJSON 1.7.19 vendorizado para JSON; OpenSpec 2.3.0 como herramienta de planificación. No se usarán bases de datos externas, C++ ni aplicaciones web.
- **Plataforma:** Windows 11 de 64 bits; la capa TUI se aísla para permitir un backend alternativo en el futuro.
- **Documentación:** se crearán especificaciones OpenSpec, documentos de arquitectura, wireframes SVG, estrategia de pruebas, resultados y manual de usuario.
