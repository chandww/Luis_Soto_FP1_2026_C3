# Manual de Usuario

## 1. Presentación

El Sistema de Gestión de Biblioteca es una aplicación de consola con una interfaz TUI. Permite registrar libros, estudiantes y empleados; prestar y devolver ejemplares; consultar el historial; generar reportes y ajustar la configuración. Toda la información se guarda en archivos JSON.

La planificación visual de las pantallas está en `docs/design/`:

- `menu-principal.svg`
- `dashboard.svg`
- `gestion-libros.svg`
- `gestion-estudiantes.svg`
- `gestion-empleados.svg`
- `gestion-prestamos.svg`
- `gestion-devoluciones.svg`
- `historial.svg`
- `reportes.svg`
- `configuracion.svg`

## 2. Inicio del sistema

Desde la carpeta del proyecto:

```powershell
.\build\cmake\sistema_biblioteca.exe --datos data
```

La opción `--datos` indica dónde se guardan los archivos. Si se omite, se usa `%LOCALAPPDATA%\SistemaBiblioteca\data`.

Al arrancar se muestra el **Menú principal** con diez opciones:

| Tecla | Módulo |
|---|---|
| `1` | Panel principal |
| `2` | Libros |
| `3` | Estudiantes |
| `4` | Empleados |
| `5` | Préstamos |
| `6` | Devoluciones |
| `7` | Historial de movimientos |
| `8` | Reportes |
| `9` | Configuración |
| `0` | Salir del sistema |

También se puede navegar con las flechas y abrir con `Enter`. `?` muestra la ayuda y `Esc` pide confirmación para salir.

La barra inferior muestra el estado del almacén:

- `ALMACEN OK`: los datos se cargaron correctamente.
- `JOURNAL PENDIENTE`: hay una operación incompleta que el sistema intentará completar.
- `SOLO LECTURA`: se detectó un problema de datos; se puede consultar pero no modificar.

## 3. Primeros pasos recomendados

1. **Registrar un empleado.** El primer empleado activo se usa como responsable actual de las operaciones.
2. **Registrar libros.** Sin libros no se pueden crear préstamos.
3. **Registrar estudiantes.** Sin estudiantes activos tampoco se pueden crear préstamos.
4. **Registrar un préstamo.** El sistema descuenta un ejemplar disponible.
5. **Registrar la devolución.** El sistema restaura la disponibilidad y registra la tardanza si corresponde.
6. **Consultar historial y reportes.** Permiten revisar la trazabilidad y el estado general.

## 4. Uso de listados y formularios

### 4.1 Listados

| Tecla | Acción |
|---|---|
| Flechas arriba/abajo | Mover la selección. |
| Inicio / Fin | Ir al primer o último registro. |
| RePág / AvPág | Cambiar de página. |
| `Enter` o `E` | Editar el registro seleccionado. |
| `N` | Registrar uno nuevo. |
| `B` | Dar de baja el registro seleccionado. |
| `/` | Buscar por el criterio indicado en el pie. |
| `C` | Limpiar el filtro. |
| `T` | Incluir o excluir registros dados de baja. |
| `Esc` | Volver al menú principal. |

Cuando el filtro no encuentra resultados, el listado muestra un mensaje y recuerda que se puede pulsar `N` para registrar.

### 4.2 Formularios

- Los campos con `*` son obligatorios.
- `Enter` acepta el campo y pasa al siguiente; en el último campo intenta guardar.
- `Tab` acepta el campo actual y avanza.
- `Esc` cancela todo el formulario sin guardar.
- Los valores por defecto aparecen entre corchetes; si se deja el campo vacío y se pulsa `Enter`, se conserva el valor por defecto.
- Si una validación falla, el mensaje aparece en la línea de estado y el formulario permite corregir.

### 4.3 Confirmaciones

Las bajas y la salida piden confirmación con la forma `(s/N)`. Solo `s` o `S` confirma; cualquier otra respuesta cancela. La opción segura es la de cancelar.

## 5. Panel principal

Muestra un resumen de libros activos, ejemplares totales y disponibles, estudiantes, empleados, préstamos activos y préstamos vencidos. Si hay vencidos, aparece una alerta en rojo y se puede pulsar `V` para abrir el reporte correspondiente.

Accesos rápidos:

- `V`: préstamos vencidos.
- `L`: libros.
- `E`: estudiantes.
- `P`: préstamos.
- `Esc` o `Enter`: volver al menú.

## 6. Libros

### 6.1 Registrar un libro

1. Entre en **Libros** con `2`.
2. Pulse `N`.
3. Complete los campos:
   - ISBN (10 o 13 caracteres, con dígito verificador válido).
   - Título.
   - Autor.
   - Editorial.
   - Año de publicación (1000–2100).
   - Categoría.
   - Cantidad total de ejemplares (1–100000).
4. Pulse `Enter` en el último campo.
5. El sistema confirma con `Libro registrado correctamente.`

El ISBN debe ser único. La disponibilidad inicial es igual a la cantidad total.

### 6.2 Editar un libro

Seleccione el libro y pulse `Enter` o `E`. Modifique los campos y guarde. Si el libro tiene préstamos activos, el sistema muestra cuántos y no permite reducir la cantidad por debajo de los ejemplares prestados.

### 6.3 Buscar

Pulse `/` y escriba parte del título, autor, ISBN, editorial o categoría. `C` limpia el filtro. `T` muestra también los libros dados de baja, marcados con ` BAJA`.

### 6.4 Dar de baja

Seleccione el libro y pulse `B`. La baja es lógica: conserva el historial. Se rechaza si el libro tiene préstamos activos.

## 7. Estudiantes

1. Entre en **Estudiantes** con `3`.
2. Pulse `N` y complete matrícula, nombre completo, carrera, correo y teléfono.
3. Guarde con `Enter`.

Validaciones principales:

- Matrícula única.
- Correo con una sola `@` y dominio válido.
- Teléfono con formato permitido.
- Todos los campos son obligatorios.

Para modificar, seleccione y pulse `Enter` o `E`. Para dar de baja, pulse `B`; se rechaza si el estudiante tiene préstamos activos. `T` permite ver las bajas.

## 8. Empleados

1. Entre en **Empleados** con `4`.
2. Pulse `N` y complete nombre completo, cédula, cargo, correo y teléfono.
3. Guarde con `Enter`.

La cédula debe ser única. El primer empleado activo se convierte en el responsable actual y aparece en la esquina superior derecha. Para modificar use `Enter` o `E`; para dar de baja use `B`. No se puede dar de baja a un empleado con operaciones activas que lo referencien.

## 9. Préstamos

### 9.1 Registrar un préstamo

1. Entre en **Prestamos** con `5`.
2. Pulse `N`.
3. La pantalla muestra los libros disponibles y los estudiantes activos.
4. Indique:
   - ID del libro.
   - ID del estudiante.
   - ID del empleado responsable.
   - Fecha de préstamo (`AAAA-MM-DD`).
   - Fecha límite (`AAAA-MM-DD`).
5. Pulse `Enter` en el último campo.

El sistema valida que:

- El libro y el estudiante existan y estén activos.
- El libro tenga ejemplares disponibles.
- El estudiante no supere el máximo de préstamos configurado.
- No exista el mismo libro activo para el mismo estudiante.
- La fecha límite no sea anterior a la fecha de préstamo.

Al registrar, la disponibilidad baja en uno y se crea un evento en el historial.

### 9.2 Consultar y filtrar

- `M` alterna entre préstamos activos, vencidos y todos.
- `/` busca por título del libro o nombre del estudiante.
- `C` limpia el filtro.
- `Enter` muestra el detalle del préstamo seleccionado.
- `D` abre la devolución del préstamo activo seleccionado.

En el modo de vencidos se muestra la columna de días de retraso.

## 10. Devoluciones

1. Entre en **Devoluciones** con `6`.
2. Seleccione un préstamo activo.
3. Pulse `Enter` o `D`.
4. Confirme la fecha real de devolución (`AAAA-MM-DD`).
5. Indique el ID del empleado que recibe.

El sistema:

- Verifica que el préstamo exista y siga activo.
- Comprueba que la fecha no sea anterior a la fecha del préstamo.
- Marca el préstamo como `DEVUELTO`.
- Restaura la disponibilidad del libro sin superar el total.
- Calcula la tardanza y la registra.
- Añade el evento de devolución al historial.

Una devolución duplicada se rechaza. Si no hay préstamos activos, la pantalla muestra `No hay prestamos activos pendientes de devolucion.`

## 11. Historial de movimientos

El historial es append-only y registra altas, modificaciones, bajas, préstamos y devoluciones.

- `O` alterna entre recientes primero y antiguos primero.
- `/` busca por descripción, tipo o entidad.
- `C` limpia el filtro.
- `Esc` vuelve al menú.

Cada evento muestra ID, fecha y hora, tipo, entidad y descripción.

## 12. Reportes

Entre con `8`. Los reportes disponibles son:

1. **Inventario y disponibilidad:** libros activos con ISBN, título, categoría, total y disponibles.
2. **Disponibilidad por categoría:** agrupación ordenada con número de libros, ejemplares y disponibles.
3. **Préstamos activos:** libro, estudiante, fechas y estado.
4. **Préstamos vencidos:** incluye días de retraso.
5. **Historial por rango de fechas:** pide fecha inicial y final y resume altas, modificaciones, bajas, préstamos y devoluciones.
6. **Libros más prestados:** ranking histórico por número de préstamos.

Se puede navegar con flechas y abrir con `Enter`, o usar las teclas `1`–`6`. `Esc` vuelve al menú de reportes y luego al menú principal.

## 13. Configuración

Entre con `9`. La pantalla muestra:

- Días de préstamo por defecto.
- Máximo de préstamos por estudiante.
- Tema y modo de caracteres.
- Respaldo automático.
- Ruta de datos y estado del journal.
- Advertencias del almacén, si existen.

Pulse `E` para editar:

- Días de préstamo: 1–365.
- Máximo de préstamos: 1–50.
- Tema: `claro` u `oscuro`.
- Modo de caracteres: `auto`, `si` o `no`.
- Respaldo automático: `si` o `no`.

Los valores inválidos se rechazan y se conserva la configuración anterior. Los cambios se guardan de inmediato.

Pulse `R` para crear un respaldo manual. Se crea una carpeta `backups/respaldo-AAAAMMDD-HHMMSS` con copia de los JSON y se muestra la ruta. Si el journal está pendiente, el respaldo se bloquea hasta resolverlo.

## 14. Salida y persistencia

Cada operación se guarda al confirmarse. Para salir use `0`, `Esc` o `q` y confirme. Si el almacén está en solo lectura, se pide una segunda confirmación.

No es necesario guardar manualmente. Al volver a abrir la aplicación con el mismo directorio de datos, los libros, estudiantes, empleados, préstamos, devoluciones, historial y configuración se cargan desde los archivos JSON.

## 15. Solución de problemas

| Síntoma | Causa probable | Solución |
|---|---|---|
| `No se pudo iniciar el sistema` | Ruta de datos inválida o sin permisos. | Use una carpeta escribible con `--datos`. |
| `ISBN ya registrado` | El ISBN existe en el catálogo. | Use otro ISBN o edite el libro existente. |
| `No hay ejemplares disponibles` | Todos los ejemplares están prestados. | Registre la devolución o aumente la cantidad total. |
| `El estudiante alcanzo el maximo de prestamos` | Se superó el límite configurado. | Devuelva un préstamo o ajuste el máximo en configuración. |
| `Fecha invalida` | Formato incorrecto o fecha imposible. | Use `AAAA-MM-DD`, por ejemplo `2026-12-05`. |
| `SOLO LECTURA` | Referencias inválidas, disponibilidad inconsistente o journal no recuperable. | Revise la advertencia, corrija los JSON o restaure un respaldo. |
| La pantalla muestra un aviso de tamaño | La consola es menor a 80×24. | Amplíe la ventana y pulse una tecla. |
| Aparece `JOURNAL PENDIENTE` | Una operación quedó incompleta. | Reinicie la aplicación para intentar completarla; si persiste, restaure un respaldo. |
| `*.corrupto-*` en la carpeta de datos | Se detectó un JSON inválido. | El sistema intentó restaurar desde `.bak`; revise el archivo en cuarentena. |

## 16. Recorrido de demostración

Un recorrido completo para comprobar el sistema:

1. Abra la aplicación con un directorio vacío.
2. Registre un empleado: Ana Torres, cédula `001-1234567-8`, cargo Bibliotecaria.
3. Registre un libro: *Cien Anios de Soledad*, ISBN `9780306406157`, 3 ejemplares.
4. Registre un estudiante: Luis Perez, matrícula `2024-0001`.
5. Cree un préstamo con el libro 1, estudiante 1 y empleado 1.
6. Verifique que la disponibilidad pasa de `3/3` a `2/3`.
7. Devuelva el préstamo con la fecha actual y el empleado 1.
8. Verifique que la disponibilidad vuelve a `3/3` y el préstamo queda `DEVUELTO`.
9. Abra el historial y compruebe los eventos de alta, préstamo y devolución.
10. Abra el reporte de inventario y el ranking de libros más prestados.
11. Cree un respaldo manual desde configuración.
12. Salga, vuelva a abrir y confirme que los datos siguen presentes.
