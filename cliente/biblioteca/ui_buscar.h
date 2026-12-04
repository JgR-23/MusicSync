#ifndef UI_BUSCAR_H
#define UI_BUSCAR_H

#include "ui_comun.h"

/* Copia en "salida" las canciones que coinciden y devuelve cuantas son.
 * Con salida = NULL solo las cuenta. */
int filtrar_canciones(const CancionUI *catalogo, int total_catalogo,
                      CriterioBusqueda crit, const char *query, CancionUI *salida);

/* Pide criterio y texto. Antes de buscar actualiza el catalogo (recargar).
 * Devuelve true si hubo resultados y deja la busqueda en crit_out/query_out. */
bool pantalla_buscar_por(CancionUI *catalogo, int *total_catalogo,
                         RecargarCatalogo recargar,
                         CriterioBusqueda *crit_out,
                         char *query_out, size_t query_size);

#endif