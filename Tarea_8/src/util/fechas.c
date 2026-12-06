#include "fechas.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static int dias_por_mes(int anio, int mes) {
    static const int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes < 1 || mes > 12) {
        return 0;
    }
    if (mes == 2 && ((anio % 4 == 0 && anio % 100 != 0) || anio % 400 == 0)) {
        return 29;
    }
    return dias[mes - 1];
}

bool fecha_es_valida(Fecha fecha) {
    return fecha.anio >= 1 && fecha.anio <= 9999 &&
           fecha.mes >= 1 && fecha.mes <= 12 &&
           fecha.dia >= 1 && fecha.dia <= dias_por_mes(fecha.anio, fecha.mes);
}

static bool parsear_digitos(const char *texto, int n, int *salida) {
    int valor = 0;
    for (int i = 0; i < n; i++) {
        if (texto[i] < '0' || texto[i] > '9') {
            return false;
        }
        valor = valor * 10 + (texto[i] - '0');
    }
    *salida = valor;
    return true;
}

bool fecha_parsear(const char *texto, Fecha *fecha, Error *error) {
    if (texto == NULL || fecha == NULL || strlen(texto) != 10 || texto[4] != '-' || texto[7] != '-') {
        error_definir(error, ERR_VALIDACION, "La fecha debe tener formato YYYY-MM-DD", "fecha");
        return false;
    }
    Fecha tmp;
    if (!parsear_digitos(texto, 4, &tmp.anio) ||
        !parsear_digitos(texto + 5, 2, &tmp.mes) ||
        !parsear_digitos(texto + 8, 2, &tmp.dia) ||
        !fecha_es_valida(tmp)) {
        error_definir(error, ERR_VALIDACION, "La fecha no es valida", "fecha");
        return false;
    }
    *fecha = tmp;
    return true;
}

void fecha_formatear(Fecha fecha, char *buffer, size_t tam) {
    if (buffer == NULL || tam == 0) {
        return;
    }
    snprintf(buffer, tam, "%04d-%02d-%02d", fecha.anio, fecha.mes, fecha.dia);
}

static long long dias_desde_civil(int anio, int mes, int dia) {
    int y = anio - (mes <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (unsigned)((153 * (mes + (mes > 2 ? -3 : 9)) + 2) / 5 + dia - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (long long)era * 146097 + (long long)doe - 719468;
}

static Fecha civil_desde_dias(long long z) {
    z += 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int y = (int)(yoe + era * 400);
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1;
    unsigned m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2);
    Fecha f = {y, (int)m, (int)d};
    return f;
}

int fecha_comparar(Fecha a, Fecha b) {
    long long da = dias_desde_civil(a.anio, a.mes, a.dia);
    long long db = dias_desde_civil(b.anio, b.mes, b.dia);
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

Fecha fecha_sumar_dias(Fecha fecha, int dias) {
    long long d = dias_desde_civil(fecha.anio, fecha.mes, fecha.dia);
    return civil_desde_dias(d + dias);
}

int fecha_diferencia_dias(Fecha posterior, Fecha anterior) {
    long long d = dias_desde_civil(posterior.anio, posterior.mes, posterior.dia) -
                  dias_desde_civil(anterior.anio, anterior.mes, anterior.dia);
    return (int)d;
}

Fecha fecha_hoy(void) {
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);
    Fecha f = {1970, 1, 1};
    if (local != NULL) {
        f.anio = local->tm_year + 1900;
        f.mes = local->tm_mon + 1;
        f.dia = local->tm_mday;
    }
    return f;
}

void fecha_hora_ahora(FechaHora *fh) {
    if (fh == NULL) {
        return;
    }
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);
    memset(fh, 0, sizeof(*fh));
    if (local != NULL) {
        fh->fecha.anio = local->tm_year + 1900;
        fh->fecha.mes = local->tm_mon + 1;
        fh->fecha.dia = local->tm_mday;
        fh->hora = local->tm_hour;
        fh->minuto = local->tm_min;
        fh->segundo = local->tm_sec;
    }
}

void fecha_hora_formatear(FechaHora fh, char *buffer, size_t tam) {
    if (buffer == NULL || tam == 0) {
        return;
    }
    snprintf(buffer, tam, "%04d-%02d-%02d %02d:%02d:%02d",
             fh.fecha.anio, fh.fecha.mes, fh.fecha.dia,
             fh.hora, fh.minuto, fh.segundo);
}

bool fecha_hora_parsear(const char *texto, FechaHora *fh, Error *error) {
    if (texto == NULL || fh == NULL || strlen(texto) != 19 ||
        texto[4] != '-' || texto[7] != '-' || texto[10] != ' ' ||
        texto[13] != ':' || texto[16] != ':') {
        error_definir(error, ERR_VALIDACION, "La marca de tiempo debe ser YYYY-MM-DD HH:MM:SS", "timestamp");
        return false;
    }
    char fecha_txt[11];
    memcpy(fecha_txt, texto, 10);
    fecha_txt[10] = '\0';
    FechaHora tmp;
    if (!fecha_parsear(fecha_txt, &tmp.fecha, error) ||
        !parsear_digitos(texto + 11, 2, &tmp.hora) ||
        !parsear_digitos(texto + 14, 2, &tmp.minuto) ||
        !parsear_digitos(texto + 17, 2, &tmp.segundo) ||
        tmp.hora < 0 || tmp.hora > 23 ||
        tmp.minuto < 0 || tmp.minuto > 59 ||
        tmp.segundo < 0 || tmp.segundo > 59) {
        error_definir(error, ERR_VALIDACION, "La marca de tiempo no es valida", "timestamp");
        return false;
    }
    *fh = tmp;
    return true;
}
