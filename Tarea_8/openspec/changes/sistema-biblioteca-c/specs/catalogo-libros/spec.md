# Spec Delta

## Purpose

Define el comportamiento del catálogo de libros: alta, consulta, búsqueda, modificación, baja lógica y control de ejemplares disponibles.

## ADDED Requirements

### Requirement: Registro de libros

El sistema SHALL permitir registrar un libro con ISBN, título, autor, editorial, año, categoría y cantidad total de ejemplares, asignando un identificador único y estableciendo la cantidad disponible inicial igual al total.

#### Scenario: Registro válido
- **WHEN** el usuario proporciona todos los datos obligatorios válidos y una cantidad total mayor que cero
- **THEN** el sistema crea el libro con un identificador único, cantidad disponible igual al total y lo muestra en el catálogo

#### Scenario: ISBN duplicado
- **WHEN** el usuario intenta registrar un libro cuyo ISBN ya existe
- **THEN** el sistema rechaza el registro e informa que el ISBN ya está registrado

#### Scenario: Cantidad total inválida
- **WHEN** el usuario indica una cantidad total menor o igual que cero
- **THEN** el sistema rechaza el registro y muestra un error de validación

### Requirement: Consulta y listado de libros

El sistema SHALL permitir consultar un libro por su identificador y listar todos los libros no dados de baja, mostrando sus datos y su disponibilidad.

#### Scenario: Consulta por identificador
- **WHEN** el usuario solicita un libro con un identificador existente
- **THEN** el sistema muestra todos sus datos, incluida la cantidad total y disponible

#### Scenario: Identificador inexistente
- **WHEN** el usuario solicita un libro con un identificador que no existe
- **THEN** el sistema informa que el libro no fue encontrado

#### Scenario: Libro dado de baja
- **WHEN** el usuario intenta consultar un libro marcado como dado de baja
- **THEN** el sistema lo trata como no disponible para operaciones nuevas y lo excluye del listado operativo

### Requirement: Búsqueda de libros

El sistema SHALL permitir buscar libros por título, autor o ISBN, sin distinguir mayúsculas de minúsculas y mostrando coincidencias parciales.

#### Scenario: Coincidencia por título
- **WHEN** el usuario busca por una parte del título
- **THEN** el sistema muestra los libros cuyo título contiene el texto buscado

#### Scenario: Coincidencia por autor o ISBN
- **WHEN** el usuario busca por autor o por ISBN
- **THEN** el sistema muestra los libros que coinciden en el campo seleccionado

#### Scenario: Sin coincidencias
- **WHEN** la búsqueda no encuentra ningún libro
- **THEN** el sistema muestra un mensaje de resultado vacío sin modificar el catálogo

### Requirement: Modificación de libros

El sistema SHALL permitir modificar los datos de un libro existente, validando nuevamente los campos y manteniendo la coherencia entre cantidad total, préstamos activos y cantidad disponible.

#### Scenario: Modificación válida
- **WHEN** el usuario modifica datos válidos de un libro existente
- **THEN** el sistema guarda los cambios y actualiza la visualización del catálogo

#### Scenario: Reducción por debajo de préstamos activos
- **WHEN** el usuario intenta fijar una cantidad total menor que el número de préstamos activos del libro
- **THEN** el sistema rechaza la modificación e informa el mínimo permitido

#### Scenario: ISBN de otro libro
- **WHEN** el usuario intenta asignar un ISBN que pertenece a otro libro
- **THEN** el sistema rechaza la modificación por duplicidad

### Requirement: Baja lógica con auditoría

El sistema SHALL impedir la baja de un libro con préstamos activos y SHALL aplicar baja lógica cuando exista historial, conservando el registro para auditoría y excluyéndolo de las operaciones nuevas.

#### Scenario: Baja sin préstamos activos
- **WHEN** el usuario solicita dar de baja un libro sin préstamos activos
- **THEN** el sistema lo marca como dado de baja, lo oculta del catálogo operativo y registra el evento en el historial

#### Scenario: Baja con préstamos activos
- **WHEN** el usuario solicita dar de baja un libro con al menos un préstamo activo
- **THEN** el sistema rechaza la operación e informa que primero deben devolverse los ejemplares

#### Scenario: Libro sin referencias históricas
- **WHEN** el usuario da de baja un libro que nunca tuvo préstamos ni eventos asociados
- **THEN** el sistema puede eliminarlo físicamente de la colección

### Requirement: Indicador de disponibilidad

El sistema SHALL mostrar la disponibilidad de cada libro como cantidad disponible sobre cantidad total y SHALL distinguir al menos los estados disponible, bajo y agotado.

#### Scenario: Libro disponible
- **WHEN** un libro tiene todos sus ejemplares disponibles
- **THEN** el sistema muestra el indicador de disponibilidad completa

#### Scenario: Libro agotado
- **WHEN** un libro tiene cero ejemplares disponibles
- **THEN** el sistema muestra el indicador de agotado y no permite seleccionarlo para un préstamo nuevo

#### Scenario: Libro con disponibilidad parcial
- **WHEN** un libro tiene al menos un ejemplar prestado y al menos uno disponible
- **THEN** el sistema muestra el indicador de disponibilidad parcial con el conteo actualizado
