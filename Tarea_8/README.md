# Sistema de Gestión de Biblioteca en C

Aplicación de consola con interfaz TUI para administrar el catálogo de libros, los préstamos, las devoluciones, los estudiantes, los empleados y las fechas de circulación. Los datos se guardan en archivos JSON de texto plano y las colecciones usan memoria dinámica.

El proyecto se desarrolló con OpenSpec y conserva la planificación, la arquitectura y las decisiones registradas en `openspec/changes/sistema-biblioteca-c/`.

## Requisitos cubiertos

| Requisito oficial | Implementación |
|---|---|
| Interfaz gráfica tipo TUI | Menú de diez opciones, tablas, formularios, mensajes y navegación por teclado en `src/ui/`. |
| Planificación de la interfaz | Bocetos en `docs/design/*.svg`, descripción en `docs/design/wireframes.md` y mapa en `docs/design/navegacion.md`. |
| Memoria dinámica | Vectores, reserva, reasignación y liberación en `src/util/memoria.c`; tracker de bloques en la suite de pruebas. |
| Persistencia JSON | Serialización con cJSON y guardado atómico en `src/persistencia/`; archivos separados por colección. |
| Libros, préstamos, estudiantes, empleados y fechas | Entidades en `src/dominio/` y fachada de casos de uso en `src/app.c`; fechas civiles con validación de años bisiestos. |
| Estrategia de validación y pruebas | `docs/testing/estrategia.md` y resultados reproducibles en `docs/testing/resultados.md`. |

## Requisitos del entorno

- Windows 10 u 11 de 64 bits.
- Compilador C compatible con C11. Verificado con MinGW-W64 GCC 14.2.0.
- CMake 3.20 o superior y Ninja para la compilación recomendada.
- Consola de al menos 80 columnas por 24 filas.

El proyecto no requiere bibliotecas externas descargadas en tiempo de compilación: cJSON 1.7.19 está incluido en `third_party/cJSON/`.

## Compilación

Con CMake y Ninja:

```powershell
cmake --preset debug
cmake --build build/cmake
```

Para una compilación optimizada:

```powershell
cmake --preset release
cmake --build build/cmake
```

Si el compilador no está en `PATH`:

```powershell
$env:Path = 'C:\Program Files\CodeBlocks\MinGW\bin;' + $env:Path
cmake --preset debug
cmake --build build/cmake
```

También se incluye un `Makefile` alternativo:

```powershell
mingw32-make
```

Los binarios quedan en `build/cmake/sistema_biblioteca.exe` y `build/cmake/test_core.exe`.

## Ejecución

Datos por defecto en `%LOCALAPPDATA%\SistemaBiblioteca\data`:

```powershell
.\build\cmake\sistema_biblioteca.exe
```

Datos de ejemplo incluidos en el repositorio:

```powershell
.\build\cmake\sistema_biblioteca.exe --datos data
```

Directorio de datos explícito:

```powershell
.\build\cmake\sistema_biblioteca.exe --datos C:\ruta\a\mis\datos
```

Opciones de línea de comandos:

| Opción | Efecto |
|---|---|
| `--datos <ruta>` | Usa la ruta indicada para los archivos JSON. |
| `--datos=<ruta>` | Forma equivalente con signo igual. |
| `--ayuda`, `-h`, `/?` | Muestra la ayuda y termina. |
| `--version`, `-v` | Muestra la versión y termina. |

## Uso rápido

1. Abra **Empleados** y registre al menos un empleado; será el responsable actual.
2. Abra **Libros** y registre el catálogo con ISBN, autor, editorial, año y ejemplares.
3. Abra **Estudiantes** y registre a las personas que pueden recibir préstamos.
4. Abra **Prestamos**, pulse `N` y elija libro, estudiante, empleado y fechas.
5. Abra **Devoluciones**, seleccione el préstamo y confirme la fecha real.
6. Consulte **Historial**, **Reportes** y **Panel principal** para revisar el estado.
7. Salga con `0` o `Esc`; los cambios ya están guardados en JSON.

Teclas principales:

| Tecla | Acción |
|---|---|
| Flechas, Inicio, Fin, RePág, AvPág | Navegar por listas y menús. |
| `Enter` | Abrir, confirmar, guardar o avanzar de campo. |
| `Esc` | Cancelar la captura o volver a la pantalla anterior. |
| `N`, `E`, `B` | Crear, editar o dar de baja en los listados. |
| `/`, `C`, `T` | Buscar, limpiar el filtro o incluir registros dados de baja. |
| `M`, `D` | Cambiar el filtro de préstamos o devolver el préstamo seleccionado. |
| `1`–`9`, `0` | Acceso directo a los módulos o salida desde el menú principal. |

En formularios, `Enter` acepta el campo actual. Si un campo muestra un valor por defecto entre corchetes, dejar el campo vacío conserva ese valor. `Esc` cancela todo el formulario sin guardar.

## Estructura del proyecto

```text
src/
  app.c, app.h              Fachada de casos de uso
  main.c                    Punto de entrada y opciones CLI
  dominio/                  Libros, estudiantes, empleados, préstamos, devoluciones, historial
  persistencia/             JSON, archivos, almacén, journal y configuración
  ui/                       Consola Win32, componentes, pantallas y menú TUI
  util/                     Errores, memoria, fechas, texto y validación
tests/test_core.c           Suite automatizada del núcleo y de integración
third_party/cJSON/          cJSON 1.7.19 con su licencia
data/                       Datos JSON de ejemplo
docs/architecture/          Arquitectura, modelo de datos, persistencia y decisiones
docs/design/                Bocetos SVG, wireframes y navegación
docs/testing/               Estrategia y resultados de pruebas
openspec/                   Cambio OpenSpec con proposal, design, specs y tasks
```

## Archivos de datos

El directorio de datos contiene:

| Archivo | Contenido |
|---|---|
| `libros.json` | Catálogo y disponibilidad. |
| `estudiantes.json` | Estudiantes registrados. |
| `empleados.json` | Empleados y responsable actual. |
| `prestamos.json` | Préstamos activos y devueltos. |
| `historial.json` | Eventos de auditoría append-only. |
| `configuracion.json` | Días de préstamo, máximo por estudiante y preferencias. |
| `journal.json` | Intención de la última operación para recuperación. |

Cada guardado escribe un archivo temporal, conserva la versión anterior como `.bak` cuando corresponde y reemplaza el archivo principal de forma atómica. Si un archivo está corrupto, se mueve a `*.corrupto-AAAAMMDD-HHMMSS` y se intenta recuperar desde `.bak`.

## Pruebas

```powershell
ctest --test-dir build/cmake --output-on-failure
```

La suite ejecuta 239 afirmaciones y comprueba, entre otros casos, fechas, texto, validación, memoria dinámica, JSON, recuperación de archivos corruptos, BOM, reparación de identificadores, configuración persistente, modificaciones, bajas lógicas, préstamos vencidos e integración completa de préstamo y devolución. Al finalizar verifica que no queden bloques de memoria activos.

Análisis estático:

```powershell
cppcheck --enable=warning,performance,portability --check-level=exhaustive `
  --std=c11 --inline-suppr --suppress=missingIncludeSystem --suppress=unusedFunction `
  -Isrc -Ithird_party/cJSON src
```

## Documentación

- `docs/architecture/arquitectura.md`: capas y dependencias.
- `docs/architecture/modelo-datos.md`: entidades, invariantes y reglas de circulación.
- `docs/architecture/persistencia.md`: protocolo de guardado, respaldo y journal.
- `docs/design/wireframes.md`: bocetos y estados de las diez pantallas.
- `docs/design/navegacion.md`: transiciones y atajos.
- `docs/testing/estrategia.md`: niveles, comandos y criterios de aceptación.
- `docs/testing/resultados.md`: resultados reales de la verificación.
- `docs/manual-usuario.md`: recorridos completos de uso.

## Limitaciones conocidas

- AddressSanitizer no está disponible en el toolchain MinGW utilizado; la gestión de memoria se verifica con el tracker interno y con Cppcheck.
- La interfaz requiere una consola interactiva de Windows; no está pensada para ejecutarse en entornos sin escritorio.
- Las preferencias de tema y modo de caracteres se guardan y se muestran en configuración; la paleta de la TUI y la salida UTF-8 son fijas en esta versión.
- El tamaño mínimo de ventana es 80×24; por debajo se muestra un aviso y se espera a que la ventana se amplíe.
