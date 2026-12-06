# Spec Delta

## Purpose

Define los requisitos de administración de memoria dinámica para las colecciones de registros, incluidos crecimiento, comprobación de fallos y liberación segura.

## ADDED Requirements

### Requirement: Colecciones dinámicas

El sistema SHALL almacenar libros, estudiantes, empleados, préstamos e historial en colecciones dinámicas cuyo tamaño pueda aumentar durante la ejecución, sin una capacidad fija predefinida.

#### Scenario: Agregar un registro
- **WHEN** se agrega un registro y la colección no tiene capacidad libre
- **THEN** el sistema amplía la colección y conserva todos los registros anteriores

#### Scenario: Colección vacía
- **WHEN** se crea una colección sin registros
- **THEN** el sistema puede agregar el primer registro sin depender de una capacidad estática

#### Scenario: Muchos registros
- **WHEN** se agregan más registros que la capacidad inicial
- **THEN** el sistema continúa funcionando y mantiene el acceso correcto a todos los elementos

### Requirement: Crecimiento seguro con reasignación

El sistema SHALL ampliar las colecciones mediante reasignación controlada, comprobando desbordamientos de tamaño y conservando el bloque original cuando la reasignación falla.

#### Scenario: Crecimiento exitoso
- **WHEN** la reasignación de memoria se completa correctamente
- **THEN** el sistema actualiza el puntero y la capacidad sin perder los datos existentes

#### Scenario: Crecimiento fallido
- **WHEN** la reasignación falla
- **THEN** el sistema conserva el bloque original, no incrementa la capacidad y reporta el error

#### Scenario: Desbordamiento de tamaño
- **WHEN** el cálculo de la nueva capacidad excedería el tamaño máximo representable
- **THEN** el sistema rechaza el crecimiento y reporta el error sin intentar la asignación

### Requirement: Comprobación de asignaciones

El sistema SHALL comprobar el resultado de cada asignación y reasignación de memoria y SHALL propagar un error controlado cuando no haya memoria disponible.

#### Scenario: Asignación fallida
- **WHEN** una asignación devuelve un puntero nulo
- **THEN** la operación informa el error y no continúa como si la memoria hubiera sido reservada

#### Scenario: Reasignación fallida
- **WHEN** una reasignación devuelve un puntero nulo
- **THEN** el sistema mantiene el puntero y los datos anteriores intactos

#### Scenario: Error propagado a la interfaz
- **WHEN** una operación falla por falta de memoria
- **THEN** la interfaz muestra un mensaje de error y el sistema permanece en un estado consistente

### Requirement: Liberación y prevención de fugas

El sistema SHALL liberar toda la memoria dinámica al eliminar registros y al cerrar la aplicación, y SHALL evitar fugas y liberaciones duplicadas.

#### Scenario: Liberación al cerrar
- **WHEN** el programa finaliza normalmente
- **THEN** todas las colecciones y sus bloques asociados se liberan

#### Scenario: Liberación tras eliminación física
- **WHEN** un registro se elimina físicamente de una colección
- **THEN** el espacio se reutiliza o se libera correctamente y no queda un puntero accesible al registro eliminado

#### Scenario: Detección de fugas en pruebas
- **WHEN** se ejecuta la suite de pruebas con el detector de memoria
- **THEN** el resultado final reporta cero bloques no liberados

### Requirement: Seguridad de punteros e índices

El sistema SHALL evitar accesos fuera de los límites, punteros colgantes y uso de memoria liberada en todas las operaciones sobre colecciones.

#### Scenario: Índice fuera de rango
- **WHEN** una operación solicita un elemento con un índice inválido
- **THEN** el sistema rechaza el acceso y no lee ni escribe fuera de la colección

#### Scenario: Puntero liberado
- **WHEN** se libera una colección
- **THEN** el puntero se invalida y no puede volver a utilizarse como si apuntara a datos válidos

#### Scenario: Eliminación de un elemento intermedio
- **WHEN** se elimina un registro que no es el último de la colección
- **THEN** el sistema reubica los elementos restantes y conserva la integridad de la colección
