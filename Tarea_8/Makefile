CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Isrc -Ithird_party/cJSON
LDFLAGS ?=

BUILD_DIR := build
APP := $(BUILD_DIR)/sistema_biblioteca.exe
TEST := $(BUILD_DIR)/test_core.exe

CJSON_SRC := third_party/cJSON/cJSON.c

CORE_SRC := \
	src/app.c \
	src/dominio/devolucion.c \
	src/dominio/empleado.c \
	src/dominio/estudiante.c \
	src/dominio/historial.c \
	src/dominio/libro.c \
	src/dominio/prestamo.c \
	src/persistencia/almacen.c \
	src/persistencia/archivo.c \
	src/persistencia/configuracion.c \
	src/persistencia/journal.c \
	src/persistencia/json.c \
	src/util/error.c \
	src/util/fechas.c \
	src/util/memoria.c \
	src/util/texto.c \
	src/util/validacion.c

UI_SRC := \
	src/ui/comun.c \
	src/ui/consola.c \
	src/ui/pantallas.c \
	src/ui/tui.c

ALL_CORE := $(CORE_SRC) $(CJSON_SRC)

.PHONY: all test clean run run-test

all: $(APP)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(APP): $(ALL_CORE) $(UI_SRC) src/main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST): $(ALL_CORE) tests/test_core.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

test: $(TEST)
	$(TEST)

run: $(APP)
	$(APP)

run-test: $(TEST)
	$(TEST)

clean:
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
