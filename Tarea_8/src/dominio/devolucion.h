#ifndef BIBLIOTECA_DOMINIO_DEVOLUCION_H
#define BIBLIOTECA_DOMINIO_DEVOLUCION_H

#include <stdbool.h>

#include "dominio/libro.h"
#include "dominio/prestamo.h"
#include "util/error.h"
#include "util/fechas.h"

bool devolucion_es_tardia(const Prestamo *prestamo, Fecha fecha_real);
bool devolucion_aplicar(Prestamo *prestamo, Libro *libro, Fecha fecha_real,
                        int empleado_id, Error *error);

#endif
