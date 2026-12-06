# Spec Delta

## Purpose

Define el comportamiento de la interfaz TUI: menús, tablas, formularios, mensajes, navegación por teclado y presentación visual en terminal.

## ADDED Requirements

### Requirement: Menú principal

El sistema SHALL presentar un menú principal con las opciones de panel principal, libros, estudiantes, empleados, préstamos, devoluciones, historial, reportes, configuración y salida.

#### Scenario: Menú completo
- **WHEN** el programa inicia correctamente
- **THEN** muestra el menú principal con las diez opciones y la opción activa resaltada

#### Scenario: Selección de módulo
- **WHEN** el usuario selecciona una opción del menú
- **THEN** el sistema abre la pantalla correspondiente y actualiza la ruta de navegación

#### Scenario: Salida
- **WHEN** el usuario selecciona la opción de salir
- **THEN** el sistema solicita confirmación antes de cerrar y guarda los cambios pendientes

### Requirement: Navegación por teclado

El sistema SHALL permitir operar todas las pantallas únicamente con teclado, usando flechas, Enter, Escape, Tab, Inicio, Fin y teclas de página.

#### Scenario: Navegación entre opciones
- **WHEN** el usuario pulsa las flechas arriba o abajo
- **THEN** el foco se mueve entre las opciones o filas visibles

#### Scenario: Confirmar y volver
- **WHEN** el usuario pulsa Enter sobre una opción o Escape en una pantalla secundaria
- **THEN** el sistema ejecuta la acción o vuelve a la pantalla anterior

#### Scenario: Navegación entre campos
- **WHEN** el usuario pulsa Tab o Shift+Tab en un formulario
- **THEN** el foco avanza o retrocede al campo correspondiente

### Requirement: Tablas de datos

El sistema SHALL mostrar los registros en tablas con encabezados, columnas alineadas, indicador de fila seleccionada, paginación y contador de resultados.

#### Scenario: Tabla con resultados
- **WHEN** una pantalla de listado tiene registros
- **THEN** el sistema muestra encabezados, filas y el total de resultados

#### Scenario: Tabla vacía
- **WHEN** una pantalla de listado no tiene registros
- **THEN** el sistema muestra un estado vacío con una indicación de cómo crear el primer registro

#### Scenario: Paginación
- **WHEN** hay más registros que filas visibles
- **THEN** el sistema muestra la página actual y permite avanzar o retroceder

### Requirement: Formularios de captura

El sistema SHALL presentar formularios con etiquetas, campos obligatorios, campo activo resaltado y mensajes de error junto al campo que no cumple la validación.

#### Scenario: Formulario válido
- **WHEN** el usuario completa los campos obligatorios y confirma
- **THEN** el sistema valida, guarda el registro y muestra una confirmación

#### Scenario: Campo obligatorio vacío
- **WHEN** el usuario intenta guardar con un campo obligatorio vacío
- **THEN** el sistema impide el guardado, resalta el campo y muestra el error correspondiente

#### Scenario: Cancelar formulario
- **WHEN** el usuario pulsa Escape durante la captura
- **THEN** el sistema descarta los cambios no guardados y vuelve a la pantalla anterior

### Requirement: Mensajes, confirmaciones y errores

El sistema SHALL mostrar mensajes claros de éxito, error, advertencia y confirmación, y SHALL solicitar confirmación explícita antes de operaciones destructivas.

#### Scenario: Confirmación de baja
- **WHEN** el usuario solicita eliminar o dar de baja un registro
- **THEN** el sistema muestra un diálogo de confirmación con la opción segura seleccionada por defecto

#### Scenario: Error de operación
- **WHEN** una operación no puede completarse
- **THEN** el sistema muestra el motivo y conserva el estado anterior

#### Scenario: Operación exitosa
- **WHEN** una operación se completa correctamente
- **THEN** el sistema muestra un mensaje de éxito y actualiza la pantalla

### Requirement: Presentación visual y compatibilidad

El sistema SHALL usar encabezados, separadores, colores y resaltados cuando la terminal lo permita, y SHALL ofrecer un modo ASCII de respaldo cuando no sea posible mostrar caracteres Unicode.

#### Scenario: Terminal con color
- **WHEN** la terminal soporta color y UTF-8
- **THEN** el sistema muestra la paleta, los separadores y los indicadores de estado configurados

#### Scenario: Terminal sin Unicode
- **WHEN** la terminal no soporta correctamente UTF-8
- **THEN** el sistema utiliza caracteres ASCII y mantiene la legibilidad

#### Scenario: Terminal demasiado pequeña
- **WHEN** el área de la terminal es menor que el mínimo requerido
- **THEN** el sistema muestra un aviso y evita dibujar una interfaz incompleta

### Requirement: Barra de estado y ayuda contextual

El sistema SHALL mostrar en la parte inferior las teclas disponibles para la pantalla actual y el estado del almacenamiento.

#### Scenario: Atajos contextuales
- **WHEN** el usuario entra en una pantalla
- **THEN** la barra inferior muestra los atajos válidos para esa pantalla

#### Scenario: Estado de guardado
- **WHEN** hay cambios pendientes o un error de guardado
- **THEN** la barra de estado lo indica de forma visible

#### Scenario: Ayuda
- **WHEN** el usuario pulsa la tecla de ayuda
- **THEN** el sistema muestra una referencia de navegación y operaciones de la pantalla actual
