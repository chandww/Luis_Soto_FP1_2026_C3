# Spec Delta

## Purpose

Define el comportamiento de persistencia en archivos JSON separados, con carga al iniciar, guardado seguro, respaldos y recuperación ante errores.

## ADDED Requirements

### Requirement: Archivos de datos separados

El sistema SHALL almacenar libros, estudiantes, empleados, préstamos, historial y configuración en archivos JSON independientes dentro de `data/`, y SHALL crearlos automáticamente cuando no existan.

#### Scenario: Primer inicio
- **WHEN** el programa inicia y los archivos de datos no existen
- **THEN** el sistema crea cada archivo con una estructura JSON válida y vacía

#### Scenario: Archivo faltante posterior
- **WHEN** falta uno de los archivos de datos
- **THEN** el sistema lo crea sin eliminar ni sobrescribir los demás

#### Scenario: Directorio de datos inexistente
- **WHEN** el directorio `data/` no existe
- **THEN** el sistema lo crea antes de guardar los archivos

### Requirement: Carga inicial de datos

El sistema SHALL cargar todos los registros al iniciar y SHALL validar la estructura, los tipos y las referencias antes de habilitar las operaciones.

#### Scenario: Carga correcta
- **WHEN** los archivos contienen JSON válido y referencias consistentes
- **THEN** el sistema restaura los registros y muestra los datos en la interfaz

#### Scenario: JSON inválido
- **WHEN** un archivo no puede interpretarse como JSON válido
- **THEN** el sistema informa el error, conserva el archivo problemático y aplica el mecanismo de recuperación

#### Scenario: Referencia inexistente
- **WHEN** un préstamo referencia un libro, estudiante o empleado inexistente
- **THEN** el sistema informa la inconsistencia y no habilita operaciones sobre ese registro hasta resolverla

### Requirement: Guardado atómico

El sistema SHALL guardar cada archivo mediante un archivo temporal, validación del contenido y reemplazo del original, y SHALL crear un respaldo antes de sobrescribir.

#### Scenario: Guardado exitoso
- **WHEN** el usuario confirma una operación que modifica datos
- **THEN** el sistema escribe el temporal, lo valida, respalda el archivo anterior y reemplaza el original de forma segura

#### Scenario: Fallo durante la escritura
- **WHEN** ocurre un error al escribir el archivo temporal
- **THEN** el sistema conserva intacto el archivo original e informa el fallo

#### Scenario: Fallo durante la validación
- **WHEN** el contenido del temporal no puede validarse como JSON correcto
- **THEN** el sistema descarta el temporal y conserva el archivo original

### Requirement: Recuperación ante corrupción

El sistema SHALL intentar recuperar los datos desde el respaldo cuando el archivo principal esté corrupto, y SHALL conservar una copia del archivo corrupto para diagnóstico.

#### Scenario: Archivo principal corrupto
- **WHEN** el archivo principal no puede cargarse y existe un respaldo válido
- **THEN** el sistema carga el respaldo, informa la recuperación y conserva el archivo corrupto con un nombre de diagnóstico

#### Scenario: Archivo y respaldo corruptos
- **WHEN** tanto el archivo principal como el respaldo son inválidos
- **THEN** el sistema informa el problema y solicita confirmación antes de iniciar con una colección vacía

#### Scenario: Respaldo inexistente
- **WHEN** el archivo principal está corrupto y no existe respaldo
- **THEN** el sistema conserva el archivo corrupto e informa que no fue posible recuperar los datos

### Requirement: Errores de lectura y escritura

El sistema SHALL comprobar los resultados de las operaciones de archivo y SHALL informar al usuario sin perder información ante permisos insuficientes, disco lleno o rutas inválidas.

#### Scenario: Permiso denegado
- **WHEN** el sistema no puede escribir un archivo por permisos insuficientes
- **THEN** informa el error y mantiene los datos en memoria sin marcar la operación como guardada

#### Scenario: Disco lleno
- **WHEN** la escritura falla por falta de espacio
- **THEN** el sistema conserva el archivo original y muestra un mensaje de error de almacenamiento

#### Scenario: Ruta inválida
- **WHEN** la ruta de datos no es accesible
- **THEN** el sistema informa el problema y no sobrescribe archivos existentes

### Requirement: Formato JSON versionado

El sistema SHALL incluir una versión de formato y la secuencia de identificadores en cada archivo de datos, y SHALL mantener un JSON válido y legible.

#### Scenario: Archivo con versión
- **WHEN** el sistema guarda un archivo de datos
- **THEN** el archivo incluye la versión de formato y la siguiente secuencia de identificadores

#### Scenario: Versión no soportada
- **WHEN** el sistema encuentra una versión de formato que no puede interpretar
- **THEN** rechaza la carga y solicita intervención sin sobrescribir el archivo

#### Scenario: Guardado sin pérdida de campos
- **WHEN** el sistema guarda y vuelve a cargar un registro
- **THEN** todos los campos persistidos conservan su valor
