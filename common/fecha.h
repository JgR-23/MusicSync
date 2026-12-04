#ifndef FECHA_H
#define FECHA_H

#define LON_FECHA 11   /* "AAAA-MM-DD" + '\0' */

int fecha_valida(const char *fecha);     /* 1 = AAAA-MM-DD y el dia existe  */
int fecha_es_futura(const char *fecha);  /* 1 = ese dia todavia no llega    */

#endif
