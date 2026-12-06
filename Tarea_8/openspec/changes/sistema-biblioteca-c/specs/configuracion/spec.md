# Spec Delta

## Purpose

Define el comportamiento de la configuración del sistema: parámetros de circulación, preferencias de interfaz, respaldos y persistencia de ajustes.

## ADDED Requirements

### Requirement: Parámetros configurables

El sistema SHALL permitir configurar los días de préstamo por defecto, el máximo de préstamos activos por estudiante, el tema de color, el modo de caracteres y el respaldo automático.

#### Scenario: Cambio de días de préstamo
- **WHEN** el usuario establece una cantidad válida de días de préstamo por defecto
- **THEN** el sistema la usa en los nuevos préstamos sin modificar los préstamos existentes

#### Scenario: Cambio de límite de préstamos
- **WHEN** el usuario establece un máximo válido de préstamos activos por estudiante
- **THEN** el sistema aplica el nuevo límite a los préstamos registrados después del cambio

#### Scenario: Preferencia de interfaz
- **WHEN** el usuario cambia el tema o el modo de caracteres
- **THEN** el sistema aplica la preferencia en la siguiente actualización de pantalla

### Requirement: Validación de configuración

El sistema SHALL rechazar valores de configuración fuera de rango o incompatibles y SHALL conservar la configuración anterior cuando la validación falla.

#### Scenario: Días fuera de rango
- **WHEN** el usuario introduce una cantidad de días menor que uno o mayor que el máximo permitido
- **THEN** el sistema rechaza el valor e informa el rango válido

#### Scenario: Límite inválido
- **WHEN** el usuario introduce un máximo de préstamos menor que uno
- **THEN** el sistema rechaza el valor y conserva el límite anterior

#### Scenario: Valor no numérico
- **WHEN** el usuario introduce texto donde se espera un número
- **THEN** el sistema rechaza el valor y muestra el formato esperado

### Requirement: Persistencia de configuración

El sistema SHALL guardar la configuración en un archivo JSON y SHALL conservarla entre ejecuciones.

#### Scenario: Guardado de ajustes
- **WHEN** el usuario guarda cambios válidos de configuración
- **THEN** el sistema los persiste y los aplica en la sesión actual

#### Scenario: Reinicio del programa
- **WHEN** el programa se cierra y vuelve a abrirse
- **THEN** la configuración guardada se carga automáticamente

#### Scenario: Configuración ausente
- **WHEN** el archivo de configuración no existe
- **THEN** el sistema crea una configuración con valores por defecto

### Requirement: Respaldo manual de datos

El sistema SHALL permitir crear un respaldo de los archivos de datos y SHALL informar la ruta y el resultado de la operación.

#### Scenario: Respaldo exitoso
- **WHEN** el usuario solicita crear un respaldo y los archivos son accesibles
- **THEN** el sistema crea una copia con marca temporal e informa la ruta

#### Scenario: Respaldo fallido
- **WHEN** el sistema no puede escribir el respaldo
- **THEN** informa el error y conserva los archivos originales intactos

#### Scenario: Sin datos para respaldar
- **WHEN** el usuario solicita un respaldo sin archivos de datos
- **THEN** el sistema informa que no hay datos disponibles para respaldar
