# Spec Delta

## Purpose

Define el comportamiento de las consultas agregadas y reportes de inventario, disponibilidad, circulación, vencimientos e historial.

## ADDED Requirements

### Requirement: Panel principal de resumen

El sistema SHALL mostrar en el panel principal un resumen con la cantidad de libros, ejemplares, estudiantes, empleados, préstamos activos y préstamos vencidos.

#### Scenario: Resumen con datos
- **WHEN** el usuario abre el panel principal y existen registros
- **THEN** el sistema muestra los totales actualizados y las alertas de vencimiento

#### Scenario: Resumen vacío
- **WHEN** el usuario abre el panel principal sin registros
- **THEN** el sistema muestra ceros y una indicación para comenzar a registrar datos

#### Scenario: Alertas de vencimiento
- **WHEN** existen préstamos vencidos
- **THEN** el panel principal muestra la cantidad y un acceso directo al listado de vencidos

### Requirement: Reporte de inventario y disponibilidad

El sistema SHALL generar un reporte de inventario con la cantidad total y disponible por libro y por categoría.

#### Scenario: Inventario general
- **WHEN** el usuario solicita el inventario
- **THEN** el sistema muestra todos los libros activos con sus existencias y disponibilidad

#### Scenario: Disponibilidad por categoría
- **WHEN** el usuario solicita el reporte por categoría
- **THEN** el sistema agrupa los libros por categoría e indica totales y disponibles

#### Scenario: Sin libros
- **WHEN** no existen libros activos
- **THEN** el sistema muestra un reporte vacío sin errores

### Requirement: Reporte de préstamos activos y vencidos

El sistema SHALL generar reportes de préstamos activos y de préstamos vencidos con los datos del libro, estudiante y fechas.

#### Scenario: Préstamos activos
- **WHEN** el usuario solicita los préstamos activos
- **THEN** el sistema muestra únicamente los préstamos no devueltos con sus fechas y responsables

#### Scenario: Préstamos vencidos
- **WHEN** el usuario solicita los préstamos vencidos
- **THEN** el sistema muestra los préstamos activos cuya fecha límite es anterior a hoy y calcula los días de retraso

#### Scenario: Sin préstamos vencidos
- **WHEN** no existen préstamos vencidos
- **THEN** el sistema muestra un mensaje indicando que no hay retrasos

### Requirement: Reporte de historial por rango de fechas

El sistema SHALL generar un reporte de movimientos para un rango de fechas válido, agrupado por tipo de evento.

#### Scenario: Rango con resultados
- **WHEN** el usuario indica un rango de fechas válido con movimientos
- **THEN** el sistema muestra los eventos del rango y sus totales por tipo

#### Scenario: Rango sin resultados
- **WHEN** el usuario indica un rango de fechas válido sin movimientos
- **THEN** el sistema muestra un reporte vacío sin errores

#### Scenario: Rango inválido
- **WHEN** la fecha inicial es posterior a la final
- **THEN** el sistema rechaza la consulta e informa la inconsistencia

### Requirement: Reporte de libros más prestados

El sistema SHALL generar un reporte de libros ordenado por cantidad histórica de préstamos, de mayor a menor.

#### Scenario: Ranking con datos
- **WHEN** el usuario solicita los libros más prestados
- **THEN** el sistema muestra los libros con su cantidad de préstamos en orden descendente

#### Scenario: Empate
- **WHEN** dos o más libros tienen la misma cantidad de préstamos
- **THEN** el sistema los ordena por título de forma estable y predecible

#### Scenario: Sin préstamos
- **WHEN** no existen préstamos registrados
- **THEN** el sistema muestra un ranking vacío sin errores
