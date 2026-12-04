#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "fecha.h"

int fecha_valida(const char *fecha)
{
    static const int dias_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int anio, mes, dia, maximo, i;

    if (strlen(fecha) != 10) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (fecha[i] != '-') {
                return 0;
            }
        } else if (!isdigit((unsigned char)fecha[i])) {
            return 0;
        }
    }
    if (sscanf(fecha, "%d-%d-%d", &anio, &mes, &dia) != 3 ||
        anio < 2000 || mes < 1 || mes > 12) {
        return 0;
    }
    maximo = dias_mes[mes - 1];
    if (mes == 2 && ((anio % 4 == 0 && anio % 100 != 0) || anio % 400 == 0)) {
        maximo = 29;
    }
    return dia >= 1 && dia <= maximo;
}

int fecha_es_futura(const char *fecha)
{
    char hoy[LON_FECHA];
    time_t ahora = time(NULL);
    struct tm info;

    if (fecha[0] == '\0') {
        return 0;               /* sin fecha = ya esta publicada */
    }
    localtime_r(&ahora, &info);
    strftime(hoy, sizeof(hoy), "%Y-%m-%d", &info);

    /* Las fechas AAAA-MM-DD se comparan bien como texto */
    return strcmp(fecha, hoy) > 0;
}
