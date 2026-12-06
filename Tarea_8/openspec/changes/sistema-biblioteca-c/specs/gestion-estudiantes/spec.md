# Spec Delta

## Purpose

Define el comportamiento para registrar, consultar, buscar, modificar y dar de baja estudiantes, preservando la integridad de sus préstamos e historial.

## ADDED Requirements

### Requirement: Registro de estudiantes

El sistema SHALL permitir registrar un estudiante con matrícula, nombre completo, carrera, correo electrónico y teléfono, asignando un identificador único y validando que la matrícula no esté repetida.

#### Scenario: Registro válido
- **WHEN** el usuario proporciona datos obligatorios válidos y una matrícula no registrada
- **THEN** el sistema crea el estudiante con un identificador único y lo muestra en el listado

#### Scenario: Matrícula duplicada
- **WHEN** el usuario intenta registrar un estudiante con una matrícula ya existente
- **THEN** el sistema rechaza el registro e informa la duplicidad

#### Scenario: Datos obligatorios incompletos
- **WHEN** el usuario omite un campo obligatorio o envía un valor vacío
- **THEN** el sistema rechaza el registro y señala el campo inválido

### Requirement: Consulta y listado de estudiantes

El sistema SHALL permitir consultar un estudiante por identificador y listar todos los estudiantes no dados de baja con sus datos de contacto y carrera.

#### Scenario: Consulta existente
- **WHEN** el usuario solicita un estudiante con identificador existente
- **THEN** el sistema muestra matrícula, nombre, carrera, correo y teléfono

#### Scenario: Estudiante inexistente
- **WHEN** el usuario solicita un identificador que no corresponde a ningún estudiante
- **THEN** el sistema informa que el estudiante no fue encontrado

#### Scenario: Estudiante dado de baja
- **WHEN** el usuario consulta un estudiante marcado como dado de baja
- **THEN** el sistema lo excluye de las operaciones nuevas y del listado operativo

### Requirement: Búsqueda de estudiantes

El sistema SHALL permitir buscar estudiantes por nombre o matrícula, mostrando coincidencias parciales sin distinguir mayúsculas de minúsculas.

#### Scenario: Búsqueda por nombre
- **WHEN** el usuario introduce parte del nombre de un estudiante
- **THEN** el sistema muestra los estudiantes cuyo nombre contiene el texto

#### Scenario: Búsqueda por matrícula
- **WHEN** el usuario introduce una matrícula o parte de ella
- **THEN** el sistema muestra los estudiantes cuya matrícula coincide

#### Scenario: Sin resultados
- **WHEN** la búsqueda no coincide con ningún estudiante
- **THEN** el sistema muestra un resultado vacío sin alterar los datos

### Requirement: Modificación de estudiantes

El sistema SHALL permitir modificar los datos de un estudiante existente y SHALL validar nuevamente los campos y la unicidad de la matrícula.

#### Scenario: Modificación válida
- **WHEN** el usuario modifica datos válidos de un estudiante existente
- **THEN** el sistema guarda los cambios y actualiza el listado

#### Scenario: Matrícula de otro estudiante
- **WHEN** el usuario intenta asignar una matrícula que pertenece a otro estudiante
- **THEN** el sistema rechaza la modificación por duplicidad

#### Scenario: Intento de modificar un estudiante dado de baja
- **WHEN** el usuario intenta modificar un estudiante marcado como dado de baja
- **THEN** el sistema rechaza la operación e informa que el registro no está activo

### Requirement: Baja lógica de estudiantes

El sistema SHALL impedir la baja de un estudiante con préstamos activos y SHALL aplicar baja lógica cuando exista historial, conservando el registro para auditoría y excluyéndolo de nuevas operaciones.

#### Scenario: Baja sin préstamos activos
- **WHEN** el usuario solicita dar de baja un estudiante sin préstamos activos
- **THEN** el sistema lo marca como dado de baja, lo oculta del listado operativo y registra el evento en el historial

#### Scenario: Baja con préstamos activos
- **WHEN** el usuario solicita dar de baja un estudiante con al menos un préstamo activo
- **THEN** el sistema rechaza la operación e informa que primero deben devolverse los libros

#### Scenario: Estudiante sin referencias históricas
- **WHEN** el usuario da de baja un estudiante que nunca tuvo préstamos ni eventos asociados
- **THEN** el sistema puede eliminarlo físicamente de la colección
