#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "fecha.h"

int fecha_valida(const char *fecha)
{
    static const int dias_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    /* '0' marca donde va un digito; lo demas debe coincidir tal cual */
    static const char formato[] = "0000-00-00 00:00";
    int anio, mes, dia, maximo, hora, minuto, i;
    int largo = (int)strlen(fecha);

    if (largo != 10 && largo != 16) {   /* sin hora o con hora */
        return 0;
    }
    for (i = 0; i < largo; i++) {
        if (formato[i] == '0') {
            if (!isdigit((unsigned char)fecha[i])) {
                return 0;
            }
        } else if (fecha[i] != formato[i]) {
            return 0;
        }
    }
    if (largo == 16 &&
        (sscanf(fecha + 11, "%d:%d", &hora, &minuto) != 2 ||
         hora > 23 || minuto > 59)) {
        return 0;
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
    char momento[LON_FECHA];
    time_t ahora = time(NULL);
    struct tm info;

    if (fecha[0] == '\0') {
        return 0;               /* sin fecha = ya esta publicada */
    }
    localtime_r(&ahora, &info);
    strftime(momento, sizeof(momento), "%Y-%m-%d %H:%M", &info);

    /* En formato AAAA-MM-DD HH:MM se comparan bien como texto */
    return strcmp(fecha, momento) > 0;
}
