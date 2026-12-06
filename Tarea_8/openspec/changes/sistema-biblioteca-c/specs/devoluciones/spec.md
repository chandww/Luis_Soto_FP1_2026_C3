# Spec Delta

## Purpose

Define el comportamiento para registrar devoluciones, actualizar la disponibilidad, detectar tardanzas y mantener la trazabilidad de los préstamos cerrados.

## ADDED Requirements

### Requirement: Registro de devoluciones

El sistema SHALL permitir registrar la devolución de un préstamo activo indicando la fecha real y el empleado que la recibe, y SHALL cambiar el estado del préstamo a devuelto.

#### Scenario: Devolución válida
- **WHEN** el usuario selecciona un préstamo activo e indica una fecha real válida y un empleado activo
- **THEN** el sistema marca el préstamo como devuelto, registra la fecha y el empleado, incrementa la disponibilidad y agrega el evento al historial

#### Scenario: Préstamo inexistente
- **WHEN** el usuario intenta devolver un préstamo que no existe
- **THEN** el sistema rechaza la operación e informa que el préstamo no fue encontrado

#### Scenario: Empleado inválido
- **WHEN** el usuario intenta registrar una devolución con un empleado inexistente o dado de baja
- **THEN** el sistema rechaza la operación e informa que el responsable no está disponible

### Requirement: Idempotencia de la devolución

El sistema SHALL impedir que un préstamo ya devuelto vuelva a devolverse y SHALL conservar la primera devolución registrada.

#### Scenario: Devolución duplicada
- **WHEN** el usuario intenta devolver un préstamo cuyo estado ya es devuelto
- **THEN** el sistema rechaza la operación e informa que el préstamo ya fue devuelto

#### Scenario: Préstamo no activo
- **WHEN** el usuario intenta devolver un préstamo que no está en estado activo
- **THEN** el sistema rechaza la operación sin modificar la disponibilidad ni el historial

### Requirement: Validación de la fecha de devolución

El sistema SHALL validar que la fecha real de devolución sea una fecha existente, no anterior a la fecha del préstamo y no posterior a la fecha actual.

#### Scenario: Fecha anterior al préstamo
- **WHEN** el usuario indica una fecha de devolución anterior a la fecha del préstamo
- **THEN** el sistema rechaza la devolución e informa la inconsistencia

#### Scenario: Fecha futura
- **WHEN** el usuario indica una fecha de devolución posterior a hoy
- **THEN** el sistema rechaza la devolución e informa que la fecha no puede ser futura

#### Scenario: Fecha imposible
- **WHEN** el usuario indica una fecha inexistente, como un 30 de febrero
- **THEN** el sistema rechaza la devolución y señala el formato o valor inválido

### Requirement: Detección de devoluciones tardías

El sistema SHALL marcar una devolución como tardía cuando la fecha real sea posterior a la fecha límite del préstamo, y SHALL mostrar esa condición en el historial.

#### Scenario: Devolución tardía
- **WHEN** la fecha real de devolución es posterior a la fecha límite
- **THEN** el sistema marca la devolución como tardía y lo registra en el historial

#### Scenario: Devolución dentro del plazo
- **WHEN** la fecha real de devolución es igual o anterior a la fecha límite
- **THEN** el sistema registra la devolución como puntual

#### Scenario: Devolución el mismo día del límite
- **WHEN** la fecha real de devolución coincide con la fecha límite
- **THEN** el sistema considera la devolución puntual

### Requirement: Actualización de disponibilidad al devolver

El sistema SHALL incrementar la cantidad disponible del libro al registrar una devolución válida, sin superar la cantidad total.

#### Scenario: Incremento correcto
- **WHEN** se registra una devolución válida de un libro con disponibilidad menor que el total
- **THEN** la cantidad disponible aumenta exactamente en uno

#### Scenario: Disponibilidad en el máximo
- **WHEN** la cantidad disponible ya es igual a la cantidad total
- **THEN** el sistema rechaza la devolución por inconsistencia y no supera el máximo

### Requirement: Consulta de devoluciones y pendientes

El sistema SHALL permitir consultar las devoluciones registradas y listar los préstamos pendientes de devolución.

#### Scenario: Listado de devoluciones
- **WHEN** el usuario consulta las devoluciones
- **THEN** el sistema muestra los préstamos devueltos con sus fechas y la condición de tardanza

#### Scenario: Listado de pendientes
- **WHEN** el usuario consulta los préstamos pendientes
- **THEN** el sistema muestra únicamente los préstamos en estado activo

#### Scenario: Devolución inexistente
- **WHEN** el usuario consulta una devolución que no existe
- **THEN** el sistema informa que no hay registros coincidentes
