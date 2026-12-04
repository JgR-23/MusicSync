#ifndef FECHA_H
#define FECHA_H

#define LON_FECHA 17   /* "AAAA-MM-DD HH:MM" + '\0' */

/* La hora es opcional: "AAAA-MM-DD" equivale a las 00:00 de ese dia */
int fecha_valida(const char *fecha);     /* 1 = el formato, el dia y la hora existen */
int fecha_es_futura(const char *fecha);  /* 1 = ese momento todavia no llega         */

#endif
