# Spec Delta

## Purpose

Define el comportamiento para registrar, consultar, buscar, modificar y dar de baja empleados que actúan como responsables de préstamos y devoluciones.

## ADDED Requirements

### Requirement: Registro de empleados

El sistema SHALL permitir registrar un empleado con nombre completo, cédula o identificación, cargo, correo electrónico y teléfono, asignando un identificador único y validando que la cédula no esté repetida.

#### Scenario: Registro válido
- **WHEN** el usuario proporciona datos obligatorios válidos y una cédula no registrada
- **THEN** el sistema crea el empleado con un identificador único y lo muestra en el listado

#### Scenario: Cédula duplicada
- **WHEN** el usuario intenta registrar un empleado con una cédula ya existente
- **THEN** el sistema rechaza el registro e informa la duplicidad

#### Scenario: Datos obligatorios incompletos
- **WHEN** el usuario omite un campo obligatorio o envía un valor vacío
- **THEN** el sistema rechaza el registro y señala el campo inválido

### Requirement: Consulta y listado de empleados

El sistema SHALL permitir consultar un empleado por identificador y listar todos los empleados no dados de baja con su cargo y datos de contacto.

#### Scenario: Consulta existente
- **WHEN** el usuario solicita un empleado con identificador existente
- **THEN** el sistema muestra nombre, cédula, cargo, correo y teléfono

#### Scenario: Empleado inexistente
- **WHEN** el usuario solicita un identificador que no corresponde a ningún empleado
- **THEN** el sistema informa que el empleado no fue encontrado

#### Scenario: Empleado dado de baja
- **WHEN** el usuario consulta un empleado marcado como dado de baja
- **THEN** el sistema lo excluye de las operaciones nuevas y del listado operativo

### Requirement: Búsqueda de empleados

El sistema SHALL permitir buscar empleados por nombre, cédula o cargo, mostrando coincidencias parciales sin distinguir mayúsculas de minúsculas.

#### Scenario: Búsqueda por nombre
- **WHEN** el usuario introduce parte del nombre de un empleado
- **THEN** el sistema muestra los empleados cuyo nombre contiene el texto

#### Scenario: Búsqueda por cédula o cargo
- **WHEN** el usuario busca por cédula o por cargo
- **THEN** el sistema muestra los empleados que coinciden en el campo seleccionado

#### Scenario: Sin resultados
- **WHEN** la búsqueda no coincide con ningún empleado
- **THEN** el sistema muestra un resultado vacío sin alterar los datos

### Requirement: Modificación de empleados

El sistema SHALL permitir modificar los datos de un empleado existente y SHALL validar nuevamente los campos y la unicidad de la cédula.

#### Scenario: Modificación válida
- **WHEN** el usuario modifica datos válidos de un empleado existente
- **THEN** el sistema guarda los cambios y actualiza el listado

#### Scenario: Cédula de otro empleado
- **WHEN** el usuario intenta asignar una cédula que pertenece a otro empleado
- **THEN** el sistema rechaza la modificación por duplicidad

#### Scenario: Intento de modificar un empleado dado de baja
- **WHEN** el usuario intenta modificar un empleado marcado como dado de baja
- **THEN** el sistema rechaza la operación e informa que el registro no está activo

### Requirement: Baja lógica de empleados

El sistema SHALL impedir la baja de un empleado con operaciones activas como responsable y SHALL aplicar baja lógica cuando exista historial, conservando el registro para auditoría.

#### Scenario: Baja sin operaciones activas
- **WHEN** el usuario solicita dar de baja un empleado sin préstamos activos a su cargo
- **THEN** el sistema lo marca como dado de baja, lo oculta del listado operativo y registra el evento en el historial

#### Scenario: Baja con operaciones activas
- **WHEN** el usuario solicita dar de baja un empleado que figura como responsable de un préstamo activo
- **THEN** el sistema rechaza la operación e informa la dependencia existente

#### Scenario: Empleado sin referencias históricas
- **WHEN** el usuario da de baja un empleado que nunca participó en préstamos, devoluciones ni eventos
- **THEN** el sistema puede eliminarlo físicamente de la colección

### Requirement: Selección de empleado responsable

El sistema SHALL permitir seleccionar únicamente empleados activos como responsables al registrar un préstamo o una devolución.

#### Scenario: Empleado activo seleccionado
- **WHEN** el usuario registra un préstamo o una devolución y elige un empleado activo
- **THEN** el sistema asocia el identificador del empleado a la operación

#### Scenario: Empleado dado de baja
- **WHEN** el usuario intenta seleccionar un empleado dado de baja
- **THEN** el sistema excluye al empleado de la lista de responsables y rechaza la operación si se intenta usar directamente
