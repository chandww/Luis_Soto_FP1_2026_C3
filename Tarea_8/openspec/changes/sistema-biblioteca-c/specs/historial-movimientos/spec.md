# Spec Delta

## Purpose

Define el comportamiento del historial de movimientos como registro append-only para auditar altas, cambios, bajas, préstamos y devoluciones.

## ADDED Requirements

### Requirement: Registro de eventos de auditoría

El sistema SHALL registrar un evento por cada alta, modificación, baja lógica, préstamo y devolución, incluyendo fecha y hora, tipo de movimiento, entidad afectada y empleado responsable cuando corresponda.

#### Scenario: Evento de alta
- **WHEN** se registra correctamente un libro, estudiante o empleado
- **THEN** el sistema agrega un evento de alta con la entidad y su identificador

#### Scenario: Evento de préstamo
- **WHEN** se registra correctamente un préstamo
- **THEN** el sistema agrega un evento con el libro, el estudiante y el empleado responsable

#### Scenario: Evento de devolución
- **WHEN** se registra correctamente una devolución
- **THEN** el sistema agrega un evento con el préstamo, la fecha real y la condición de tardanza

### Requirement: Historial append-only

El sistema SHALL conservar los eventos del historial sin permitir su modificación ni eliminación desde la interfaz de usuario.

#### Scenario: Intento de modificar un evento
- **WHEN** el usuario intenta modificar un evento existente
- **THEN** el sistema no ofrece la operación y conserva el evento original

#### Scenario: Intento de eliminar un evento
- **WHEN** el usuario intenta eliminar un evento existente
- **THEN** el sistema no ofrece la operación y conserva el evento original

#### Scenario: Nuevo evento
- **WHEN** ocurre una operación auditable
- **THEN** el sistema agrega un nuevo evento sin reescribir los anteriores

### Requirement: Consulta y filtrado del historial

El sistema SHALL permitir consultar el historial y filtrarlo por tipo de movimiento, entidad, identificador o rango de fechas.

#### Scenario: Filtro por tipo
- **WHEN** el usuario filtra por tipo de movimiento
- **THEN** el sistema muestra únicamente los eventos de ese tipo

#### Scenario: Filtro por entidad
- **WHEN** el usuario filtra por entidad e identificador
- **THEN** el sistema muestra los eventos relacionados con esa entidad

#### Scenario: Filtro por rango de fechas
- **WHEN** el usuario indica un rango de fechas válido
- **THEN** el sistema muestra los eventos cuya fecha y hora están dentro del rango

#### Scenario: Rango inválido
- **WHEN** el usuario indica una fecha inicial posterior a la fecha final
- **THEN** el sistema rechaza el filtro e informa la inconsistencia

### Requirement: Integridad del historial

El sistema SHALL mantener identificadores únicos y orden cronológico en los eventos, y SHALL conservar los eventos aunque la entidad referenciada haya sido dada de baja.

#### Scenario: Entidad dada de baja
- **WHEN** una entidad referenciada en el historial se marca como dada de baja
- **THEN** el evento permanece disponible y sigue mostrando la información histórica

#### Scenario: Identificador duplicado
- **WHEN** se intenta agregar un evento con un identificador ya usado
- **THEN** el sistema rechaza el evento y conserva la integridad del historial

#### Scenario: Orden cronológico
- **WHEN** el usuario consulta el historial sin filtros
- **THEN** el sistema muestra los eventos en orden cronológico descendente
