# Spec Delta

## Purpose

Define las validaciones de campos, identificadores, ISBN, correo, teléfono y fechas que protegen la integridad de todos los registros.

## ADDED Requirements

### Requirement: Validación de campos obligatorios y longitud

El sistema SHALL rechazar registros con campos obligatorios vacíos, valores compuestos solo por espacios o textos que excedan la longitud máxima permitida.

#### Scenario: Campo vacío
- **WHEN** el usuario intenta guardar un registro con un campo obligatorio vacío
- **THEN** el sistema rechaza la operación y señala el campo afectado

#### Scenario: Campo con solo espacios
- **WHEN** el usuario introduce solo espacios en un campo obligatorio
- **THEN** el sistema lo trata como vacío y rechaza la operación

#### Scenario: Texto demasiado largo
- **WHEN** un valor supera la longitud máxima del campo
- **THEN** el sistema rechaza el valor e informa el límite permitido

### Requirement: Validación de ISBN

El sistema SHALL aceptar únicamente ISBN-10 o ISBN-13 con dígito verificador válido, permitiendo guiones y espacios como separadores.

#### Scenario: ISBN-13 válido
- **WHEN** el usuario introduce un ISBN-13 con dígito verificador correcto
- **THEN** el sistema acepta y normaliza el valor

#### Scenario: ISBN-10 válido
- **WHEN** el usuario introduce un ISBN-10 con dígito verificador correcto, incluida la posibilidad de terminar en X
- **THEN** el sistema acepta y normaliza el valor

#### Scenario: ISBN inválido
- **WHEN** el usuario introduce un ISBN con longitud incorrecta, caracteres no permitidos o dígito verificador erróneo
- **THEN** el sistema rechaza el valor y muestra el motivo

### Requirement: Validación de correo electrónico y teléfono

El sistema SHALL validar que el correo electrónico tenga una estructura básica válida y que el teléfono contenga una cantidad razonable de dígitos y caracteres permitidos.

#### Scenario: Correo válido
- **WHEN** el usuario introduce un correo con usuario, arroba y dominio con punto
- **THEN** el sistema acepta el valor

#### Scenario: Correo inválido
- **WHEN** el correo no contiene arroba, contiene espacios o el dominio no es válido
- **THEN** el sistema rechaza el valor y señala el campo

#### Scenario: Teléfono inválido
- **WHEN** el teléfono contiene letras no permitidas o menos dígitos de los requeridos
- **THEN** el sistema rechaza el valor y muestra el formato esperado

### Requirement: Unicidad de identificadores y claves naturales

El sistema SHALL asignar identificadores únicos y SHALL impedir la duplicidad de ISBN, matrícula y cédula según corresponda.

#### Scenario: Identificador duplicado
- **WHEN** se intenta crear un registro con un identificador ya existente
- **THEN** el sistema rechaza la operación y conserva el registro original

#### Scenario: Matrícula duplicada
- **WHEN** se intenta registrar o modificar un estudiante con una matrícula ya usada
- **THEN** el sistema rechaza la operación por duplicidad

#### Scenario: Cédula duplicada
- **WHEN** se intenta registrar o modificar un empleado con una cédula ya usada
- **THEN** el sistema rechaza la operación por duplicidad

### Requirement: Validación de fechas

El sistema SHALL aceptar fechas en formato `YYYY-MM-DD`, rechazar fechas imposibles y validar correctamente los años bisiestos.

#### Scenario: Fecha válida
- **WHEN** el usuario introduce una fecha existente en formato `YYYY-MM-DD`
- **THEN** el sistema la acepta y la conserva sin ambigüedad

#### Scenario: Formato incorrecto
- **WHEN** la fecha no cumple el formato `YYYY-MM-DD`
- **THEN** el sistema la rechaza y muestra el formato esperado

#### Scenario: Día imposible
- **WHEN** el usuario introduce una fecha como `2025-02-29` o `2025-04-31`
- **THEN** el sistema la rechaza por no existir

#### Scenario: Año bisiesto
- **WHEN** el usuario introduce `2024-02-29`
- **THEN** el sistema acepta la fecha porque el año es bisiesto

#### Scenario: Año no bisiesto
- **WHEN** el usuario introduce `2023-02-29`
- **THEN** el sistema rechaza la fecha porque el año no es bisiesto

### Requirement: Comparación y rangos de fechas

El sistema SHALL comparar fechas cronológicamente y SHALL rechazar rangos donde la fecha inicial sea posterior a la final.

#### Scenario: Comparación correcta
- **WHEN** el sistema compara dos fechas válidas
- **THEN** determina correctamente si una es anterior, igual o posterior a la otra

#### Scenario: Rango inválido
- **WHEN** la fecha inicial de un filtro es posterior a la fecha final
- **THEN** el sistema rechaza el rango e informa la inconsistencia

#### Scenario: Diferencia de días
- **WHEN** el sistema calcula la diferencia entre dos fechas válidas
- **THEN** obtiene el número de días correcto, incluidos los cambios de mes y de año
