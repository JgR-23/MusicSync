#include <string.h>
#include <time.h>

#include "interfaz.h"
#include "menus.h"

static int menu_core(const char *const banner[], int nb,
                     const char *titulo, const char *subtitulo,
                     const char *const opciones[], int n, int inicial,
                     EstadoMenu *estado)
{
    int seleccion = (inicial >= 0 && inicial < n) ? inicial : 0;
    int inicio = estado != NULL ? estado->inicio : 0;
    time_t abierto = time(NULL);

    for (;;) {
        int filas, columnas, visibles, max_visibles, alto, ancho, total;
        int y0, y, x, i, tecla;
        int ancho_texto;

        getmaxyx(stdscr, filas, columnas);

        max_visibles = filas - nb - 10;
        if (max_visibles < 3) {
            max_visibles = 3;
        }
        visibles = n < max_visibles ? n : max_visibles;

        ancho = 46;
        for (i = 0; i < n; i++) {
            int largo = (int)strlen(opciones[i]) + 10;
            if (largo > ancho) {
                ancho = largo;
            }
        }
        if (ancho > columnas - 2) {
            ancho = columnas - 2;
        }
        alto = visibles + 6;
        total = nb + (nb > 0 ? 1 : 0) + alto;
        y0 = (filas - total) / 2;
        if (y0 < 0) {
            y0 = 0;
        }
        y = y0 + nb + (nb > 0 ? 1 : 0);
        x = (columnas - ancho) / 2;
        ancho_texto = ancho - 8;

        if (inicio > n - visibles) {     /* la lista pudo hacerse mas corta */
            inicio = n - visibles;
        }
        if (inicio < 0) {
            inicio = 0;
        }
        if (seleccion < inicio) {
            inicio = seleccion;
        }
        if (seleccion >= inicio + visibles) {
            inicio = seleccion - visibles + 1;
        }

        erase();

        for (i = 0; i < nb; i++) {
            int par = i < LINEAS_LOGO ? PAR_BANNER + i : PAR_ACENTO;

            attron(COLOR_PAIR(par) | A_BOLD);
            centrar_texto(y0 + i, 0, columnas, banner[i]);
            attroff(COLOR_PAIR(par) | A_BOLD);
        }

        dibujar_marco(y, x, alto, ancho, titulo);

        attron(COLOR_PAIR(PAR_TENUE));
        centrar_texto(y + 1, x, ancho, subtitulo);
        attroff(COLOR_PAIR(PAR_TENUE));
        dibujar_separador(y + 2, x, ancho);

        for (i = 0; i < visibles; i++) {
            int idx = inicio + i;

            if (idx == seleccion) {
                attron(atributo_seleccion());
            }
            mvprintw(y + 4 + i, x + 3, " %-*.*s ", ancho_texto, ancho_texto, opciones[idx]);
            if (idx == seleccion) {
                attroff(atributo_seleccion());
            }
        }
        if (inicio > 0) {
            mvaddch(y + 4, x + ancho - 2, '^');
        }
        if (inicio + visibles < n) {
            mvaddch(y + 3 + visibles, x + ancho - 2, 'v');
        }

        dibujar_barra_estado("Flechas: mover   ENTER: elegir   ESC: salir");
        refresh();

        tecla = estado != NULL ? leer_tecla() : getch();

        if (tecla == KEY_UP) {
            seleccion = (seleccion - 1 + n) % n;
        } else if (tecla == KEY_DOWN) {
            seleccion = (seleccion + 1) % n;
        }
        if (estado != NULL) {
            estado->marcada = seleccion;
            estado->inicio = inicio;
        }

        if (tecla == '\n' || tecla == '\r' || tecla == KEY_ENTER) {
            return seleccion;
        } else if (tecla == 27) {
            return -1;
        } else if (estado != NULL && time(NULL) - abierto >= SEGUNDOS_RECARGA) {
            return MENU_RECARGAR;
        }
    }
}

int menu_opciones(const char *titulo, const char *subtitulo,
                  const char *const opciones[], int n)
{
    return menu_core(NULL, 0, titulo, subtitulo, opciones, n, 0, NULL);
}

int menu_opciones_desde(const char *titulo, const char *subtitulo,
                        const char *const opciones[], int n, int inicial)
{
    return menu_core(NULL, 0, titulo, subtitulo, opciones, n, inicial, NULL);
}

int menu_opciones_auto(const char *titulo, const char *subtitulo,
                       const char *const opciones[], int n, EstadoMenu *estado)
{
    return menu_core(NULL, 0, titulo, subtitulo, opciones, n, estado->marcada, estado);
}

int pantalla_inicio(void)
{
    static const char *const banner[] = {
        " __  __           _      ____                   ",
        "|  \\/  |_   _ ___(_) ___/ ___| _   _ _ __   ___ ",
        "| |\\/| | | | / __| |/ __\\___ \\| | | | '_ \\ / __|",
        "| |  | | |_| \\__ \\ | (__ ___) | |_| | | | | (__ ",
        "|_|  |_|\\__,_|___/_|\\___|____/ \\__, |_| |_|\\___|",
        "                               |___/            ",
        "",
        "Tu musica, sincronizada"
    };
    static const char *const opciones[] = {
        "Iniciar sesion",
        "Registrarse",
        "Salir del sistema"
    };

    return menu_core(banner, 8, "Bienvenido", "Elige una opcion", opciones, 3, 0, NULL);
}
