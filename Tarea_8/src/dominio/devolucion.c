#include "devolucion.h"

bool devolucion_es_tardia(const Prestamo *prestamo, Fecha fecha_real) {
    if (prestamo == NULL) {
        return false;
    }
    return fecha_comparar(fecha_real, prestamo->fecha_limite) > 0;
}

bool devolucion_aplicar(Prestamo *prestamo, Libro *libro, Fecha fecha_real,
                        int empleado_id, Error *error) {
    if (prestamo == NULL || libro == NULL) {
        error_definir(error, ERR_INTERNO, "Prestamo o libro nulo", NULL);
        return false;
    }
    if (prestamo->estado != PRESTAMO_ACTIVO) {
        error_definir(error, ERR_CONFLICTO, "El prestamo ya fue devuelto", "prestamo");
        return false;
    }
    if (fecha_comparar(fecha_real, prestamo->fecha_prestamo) < 0) {
        error_definir(error, ERR_VALIDACION, "La devolucion no puede ser anterior al prestamo", "fecha");
        return false;
    }
    prestamo->estado = PRESTAMO_DEVUELTO;
    prestamo->fecha_devolucion = fecha_real;
    prestamo->empleado_devolucion_id = empleado_id;
    prestamo->es_tardia = devolucion_es_tardia(prestamo, fecha_real);
    if (libro->cantidad_disponible < libro->cantidad_total) {
        libro->cantidad_disponible++;
    }
    return true;
}
