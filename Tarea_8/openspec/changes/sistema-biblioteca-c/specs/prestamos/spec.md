# Spec Delta

## Purpose

Define el comportamiento de registro, consulta y control de préstamos, incluidas las reglas de disponibilidad, fechas, duplicados, límites y vencimientos.

## ADDED Requirements

### Requirement: Registro de préstamos

El sistema SHALL permitir registrar un préstamo activo asociando un libro, un estudiante y un empleado responsable, con fecha de préstamo y fecha límite de devolución válidas.

#### Scenario: Préstamo válido
- **WHEN** el libro tiene disponibilidad, el estudiante y el empleado están activos y las fechas son válidas
- **THEN** el sistema crea el préstamo en estado activo, descuenta un ejemplar disponible y registra el evento en el historial

#### Scenario: Fecha de préstamo futura
- **WHEN** el usuario indica una fecha de préstamo posterior a la fecha actual
- **THEN** el sistema rechaza el préstamo e informa que la fecha no puede ser futura

#### Scenario: Fecha límite anterior al préstamo
- **WHEN** el usuario indica una fecha límite anterior a la fecha de préstamo
- **THEN** el sistema rechaza el préstamo e informa la inconsistencia de fechas

### Requirement: Control de disponibilidad

El sistema SHALL impedir el préstamo de un libro sin ejemplares disponibles y SHALL mantener la cantidad disponible entre cero y la cantidad total.

#### Scenario: Libro sin disponibilidad
- **WHEN** el usuario intenta prestar un libro cuya cantidad disponible es cero
- **THEN** el sistema rechaza la operación e informa que no hay ejemplares disponibles

#### Scenario: Descuento de disponibilidad
- **WHEN** se registra un préstamo válido
- **THEN** la cantidad disponible del libro disminuye exactamente en uno

#### Scenario: Disponibilidad negativa
- **WHEN** una operación intentaría dejar la cantidad disponible por debajo de cero
- **THEN** el sistema rechaza la operación y conserva la disponibilidad anterior

### Requirement: Validación de referencias del préstamo

El sistema SHALL rechazar un préstamo cuando el estudiante, el libro o el empleado no existan o estén dados de baja.

#### Scenario: Estudiante inexistente
- **WHEN** el usuario intenta prestar a un estudiante que no existe
- **THEN** el sistema rechaza el préstamo e informa que el estudiante no fue encontrado

#### Scenario: Libro inexistente
- **WHEN** el usuario intenta prestar un libro que no existe
- **THEN** el sistema rechaza el préstamo e informa que el libro no fue encontrado

#### Scenario: Empleado inexistente o dado de baja
- **WHEN** el usuario intenta registrar un préstamo con un empleado inexistente o dado de baja
- **THEN** el sistema rechaza el préstamo e informa que el responsable no está disponible

### Requirement: Prevención de duplicados y límite de préstamos

El sistema SHALL impedir que un estudiante tenga dos préstamos activos del mismo libro y SHALL respetar el máximo configurado de préstamos activos por estudiante.

#### Scenario: Préstamo duplicado activo
- **WHEN** un estudiante ya tiene un préstamo activo del mismo libro
- **THEN** el sistema rechaza el nuevo préstamo e informa la duplicidad

#### Scenario: Límite de préstamos alcanzado
- **WHEN** un estudiante alcanzó el máximo configurado de préstamos activos
- **THEN** el sistema rechaza el nuevo préstamo e informa el límite

#### Scenario: Nuevo préstamo tras devolución
- **WHEN** el estudiante devolvió el libro y solicita un nuevo préstamo del mismo título
- **THEN** el sistema permite la operación si se cumplen las demás reglas

### Requirement: Consulta de préstamos

El sistema SHALL permitir consultar préstamos por identificador, listar los préstamos activos y filtrar por estudiante o por libro.

#### Scenario: Consulta por identificador
- **WHEN** el usuario solicita un préstamo con identificador existente
- **THEN** el sistema muestra libro, estudiante, empleado, fechas y estado

#### Scenario: Filtro por estudiante
- **WHEN** el usuario filtra los préstamos por un estudiante
- **THEN** el sistema muestra únicamente los préstamos asociados a ese estudiante

#### Scenario: Filtro por libro
- **WHEN** el usuario filtra los préstamos por un libro
- **THEN** el sistema muestra únicamente los préstamos asociados a ese libro

#### Scenario: Préstamo inexistente
- **WHEN** el usuario consulta un identificador que no existe
- **THEN** el sistema informa que el préstamo no fue encontrado

### Requirement: Detección de préstamos vencidos

El sistema SHALL considerar vencido un préstamo activo cuya fecha límite de devolución sea anterior a la fecha actual y SHALL mostrarlo en la consulta de vencidos.

#### Scenario: Préstamo vencido
- **WHEN** un préstamo está activo y su fecha límite es anterior a hoy
- **THEN** el sistema lo clasifica como vencido y lo muestra en el listado correspondiente

#### Scenario: Préstamo dentro del plazo
- **WHEN** un préstamo está activo y su fecha límite es hoy o una fecha futura
- **THEN** el sistema no lo clasifica como vencido

#### Scenario: Préstamo devuelto
- **WHEN** un préstamo fue devuelto
- **THEN** el sistema deja de clasificarlo como vencido aunque su fecha límite haya pasado
