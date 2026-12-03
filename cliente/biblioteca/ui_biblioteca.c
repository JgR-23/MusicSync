#include "ui_biblioteca.h"
#include "ui_buscar.h"
#include "interfaz.h"

#include <ncurses.h>
#include <stdio.h>
#include <string.h>

void pantalla_biblioteca(const CancionUI *catalogo, int total_catalogo,
                         AccionCancion al_elegir, const char *info) {
    CancionUI lista[MAX_CANCIONES];
    int total_completo = total_catalogo > MAX_CANCIONES ? MAX_CANCIONES : total_catalogo;
    int total = total_completo;
    memcpy(lista, catalogo, (size_t)total * sizeof(CancionUI));

    char filtro[MAX_TEXTO * 2] = "Todas";
    int filtrado = 0;   /* 1 si la lista esta filtrada por una busqueda */
    /* foco: 0 = "Buscar cancion"
     *       1 = "Quitar filtro" (solo si filtrado)
     *       despues: las canciones de la lista                           */
    int foco = 0;
    int scroll = 0;

    while (1) {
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

        int ch = getch();
        if (ch == KEY_UP) {
            if (foco > 0) foco--;
        } else if (ch == KEY_DOWN) {
            if (foco + 1 < max_foco) foco++;
        } else if (ch == '\n' || ch == KEY_ENTER) {
            if (foco == 0) {
                char nueva_etiqueta[MAX_TEXTO * 2];
                if (pantalla_buscar_por(catalogo, total_catalogo, lista, &total,
                                        nueva_etiqueta, sizeof(nueva_etiqueta))) {
                    snprintf(filtro, sizeof(filtro), "%s", nueva_etiqueta);
                    filtrado = 1;
                    foco = 2;          /* primera cancion del resultado */
                    scroll = 0;
                }
            } else if (filtrado && foco == 1) {
                /* Volver a la lista original, sin filtro */
                total = total_completo;
                memcpy(lista, catalogo, (size_t)total * sizeof(CancionUI));
                snprintf(filtro, sizeof(filtro), "Todas");
                filtrado = 0;
                foco = 0;
                scroll = 0;
            } else if (al_elegir != NULL) {
                al_elegir(&lista[foco - base]);
            }
        } else if (ch == TECLA_ESC) {
            return;
        }
    }
}