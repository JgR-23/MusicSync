#include "ui_biblioteca.h"
#include "ui_buscar.h"
#include "interfaz.h"

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Rehace la lista visible a partir del catalogo completo y del filtro activo */
static int armar_lista(const CancionUI *completo, int total_completo, int filtrado,
                       CriterioBusqueda crit, const char *query, CancionUI *lista) {
    if (filtrado) {
        return filtrar_canciones(completo, total_completo, crit, query, lista);
    }
    memcpy(lista, completo, (size_t)total_completo * sizeof(CancionUI));
    return total_completo;
}

void pantalla_biblioteca(const CancionUI *catalogo, int total_catalogo,
                         AccionCancion al_elegir, const char *info,
                         RecargarCatalogo recargar) {
    CancionUI completo[MAX_CANCIONES];   /* catalogo mas reciente */
    CancionUI lista[MAX_CANCIONES];      /* lo que se muestra     */
    int total_completo = total_catalogo > MAX_CANCIONES ? MAX_CANCIONES : total_catalogo;
    int total = total_completo;
    memcpy(completo, catalogo, (size_t)total * sizeof(CancionUI));
    memcpy(lista, catalogo, (size_t)total * sizeof(CancionUI));

    CriterioBusqueda crit = CRITERIO_NOMBRE;   /* busqueda activa */
    char query[MAX_TEXTO] = {0};
    time_t ultima_recarga = time(NULL);

    char filtro[MAX_TEXTO * 2] = "Todas";
    int filtrado = 0;   /* 1 si la lista esta filtrada por una busqueda */
    /* foco: 0 = "Buscar cancion"
     *       1 = "Quitar filtro" (solo si filtrado)
     *       despues: las canciones de la lista                           */
    int foco = 0;
    int scroll = 0;

    while (1) {
        /* Actualizacion automatica cada SEGUNDOS_RECARGA */
        if (recargar != NULL && time(NULL) - ultima_recarga >= SEGUNDOS_RECARGA) {
            int primera = filtrado ? 2 : 1;
            int id_marcada = -1;
            if (foco >= primera && foco - primera < total) {
                id_marcada = lista[foco - primera].id;
            }

            int n = recargar(completo, MAX_CANCIONES);
            if (n == -1) return;            /* se perdio la conexion */
            if (n >= 0) {
                total_completo = n;
                total = armar_lista(completo, total_completo, filtrado, crit, query, lista);

                /* La seleccion sigue a la misma cancion aunque cambie de renglon */
                for (int i = 0; i < total; i++) {
                    if (lista[i].id == id_marcada) {
                        foco = primera + i;
                        break;
                    }
                }
            }
            ultima_recarga = time(NULL);
        }

        int alto, ancho;
        getmaxyx(stdscr, alto, ancho);
        erase();
        attron(COLOR_PAIR(PAR_BORDE));
        box(stdscr, 0, 0);
        attroff(COLOR_PAIR(PAR_BORDE));

        int base = filtrado ? 2 : 1;   /* foco de la primera cancion */

        attron(COLOR_PAIR(PAR_TITULO) | A_BOLD);
        mvprintw(1, 2, "MusicSync - Biblioteca");
        attroff(COLOR_PAIR(PAR_TITULO) | A_BOLD);
        if (ancho > 36) {
            attron(COLOR_PAIR(PAR_ACENTO));
            mvprintw(1, ancho - 24, "[%.*s]", 20, filtro);
            attroff(COLOR_PAIR(PAR_ACENTO));
        }
        if (info != NULL && ancho > 76) {
            attron(COLOR_PAIR(PAR_EXITO) | A_BOLD);
            mvprintw(1, 28, "%.*s", ancho - 56, info);
            attroff(COLOR_PAIR(PAR_EXITO) | A_BOLD);
        }
        attron(COLOR_PAIR(PAR_BORDE));
        mvhline(2, 1, ACS_HLINE, ancho - 2);
        attroff(COLOR_PAIR(PAR_BORDE));

        if (foco == 0) attron(atributo_seleccion());
        mvprintw(3, 4, "%-28s", "Buscar cancion");
        if (foco == 0) attroff(atributo_seleccion());

        if (filtrado) {
            if (foco == 1) attron(atributo_seleccion());
            mvprintw(4, 4, "%-28s", "Quitar filtro (ver todas)");
            if (foco == 1) attroff(atributo_seleccion());
        }

        attron(COLOR_PAIR(PAR_BORDE));
        mvhline(5, 1, ACS_HLINE, ancho - 2);
        attroff(COLOR_PAIR(PAR_BORDE));
        attron(COLOR_PAIR(PAR_ACENTO) | A_BOLD);
        mvprintw(6, 2, "Lista de canciones (%d)", total);
        attroff(COLOR_PAIR(PAR_ACENTO) | A_BOLD);

        int top = 8;
        int visibles = alto - top - 3;
        if (visibles < 1) visibles = 1;

        int max_foco = base + total;
        if (foco >= max_foco) foco = max_foco - 1;

        int idx_sel = foco >= base ? foco - base : 0;
        if (scroll > total - visibles) scroll = total > visibles ? total - visibles : 0;
        if (idx_sel < scroll) scroll = idx_sel;
        else if (idx_sel >= scroll + visibles) scroll = idx_sel - visibles + 1;

        int ancho_titulo = ancho - 20;
        if (ancho_titulo < 10) ancho_titulo = 10;

        for (int i = 0; i < visibles; i++) {
            int idx = scroll + i;
            if (idx >= total) break;
            int item_foco = idx + base;

            if (foco == item_foco) attron(atributo_seleccion());
            mvprintw(top + i, 4, "%-*.*s  $%6.2f",
                     ancho_titulo, ancho_titulo,
                     lista[idx].titulo, lista[idx].precio);
            if (foco == item_foco) attroff(atributo_seleccion());
        }

        attron(COLOR_PAIR(PAR_BORDE));
        mvhline(alto - 2, 1, ACS_HLINE, ancho - 2);
        attroff(COLOR_PAIR(PAR_BORDE));
        attron(COLOR_PAIR(PAR_TENUE));
        mvprintw(alto - 1, 2, al_elegir != NULL
                 ? "Flechas arriba/abajo | ENTER: agregar al carrito | ESC salir"
                 : "Flechas arriba/abajo | ENTER seleccionar | ESC salir");
        attroff(COLOR_PAIR(PAR_TENUE));
        refresh();

        timeout(500);          /* espera una tecla maximo medio segundo */
        int ch = getch();
        timeout(-1);           /* las demas pantallas siguen esperando */

        if (ch == KEY_UP) {
            if (foco > 0) foco--;
        } else if (ch == KEY_DOWN) {
            if (foco + 1 < max_foco) foco++;
        } else if (ch == '\n' || ch == KEY_ENTER) {
            if (foco == 0) {
                CriterioBusqueda nuevo_crit;
                char nueva_query[MAX_TEXTO];
                if (pantalla_buscar_por(completo, &total_completo, recargar,
                                        &nuevo_crit, nueva_query, sizeof(nueva_query))) {
                    crit = nuevo_crit;
                    snprintf(query, sizeof(query), "%s", nueva_query);
                    snprintf(filtro, sizeof(filtro), "%s: %s", nombre_criterio(crit), query);
                    filtrado = 1;
                    total = armar_lista(completo, total_completo, filtrado, crit, query, lista);
                    foco = 2;          /* primera cancion del resultado */
                    scroll = 0;
                }
                ultima_recarga = 0;    /* actualizar al volver */
            } else if (filtrado && foco == 1) {
                /* Volver a la lista original, sin filtro */
                snprintf(filtro, sizeof(filtro), "Todas");
                filtrado = 0;
                total = armar_lista(completo, total_completo, filtrado, crit, query, lista);
                foco = 0;
                scroll = 0;
            } else if (al_elegir != NULL) {
                al_elegir(&lista[foco - base]);
                ultima_recarga = 0;    /* actualizar al volver */
            }
        } else if (ch == TECLA_ESC) {
            return;
        }
    }
}