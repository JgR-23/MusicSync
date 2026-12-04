#include <stdio.h>
#include <string.h>

#include "comunicacion.h"
#include "interfaz.h"
#include "ipc_util.h"
#include "menus.h"
#include "ui_compras.h"

#define MAX_COMPRAS 100

typedef struct {
    int    id;
    char   titulo[64];
    char   artista[64];
    char   fecha[12];
    double precio;
} Compra;

/* Devuelve cuantas compras hay, o -1 si se perdio la conexion */
static int cargar_compras(Compra *lista, int max)
{
    char *guardar = NULL;
    char *linea;
    int n = 0;
    int r;

    com_preparar(ACC_VER_COMPRAS);
    r = com_transaccion();
    if (r < 0) {
        return -1;
    }
    if (r != RESP_OK) {
        mostrar_aviso(com_msg->mensaje, PAR_ERROR);
        return 0;
    }
    for (linea = strtok_r(com_msg->datos, "\n", &guardar);
         linea != NULL && n < max;
         linea = strtok_r(NULL, "\n", &guardar)) {

        Compra *c = &lista[n];

        memset(c, 0, sizeof(*c));
        if (sscanf(linea, "%d;%63[^;];%63[^;];%11[^;];%lf",
                   &c->id, c->titulo, c->artista, c->fecha, &c->precio) == 5) {
            n++;
        }
    }
    return n;
}

/* Nombres de las playlists del cliente. Devuelve cuantas hay o -1 (conexion perdida) */
static int leer_nombres_playlists(char nombres[][LON_NOMBRE])
{
    char *guardar = NULL;
    char *linea;
    int n = 0;
    int r;

    com_preparar(ACC_VER_PLAYLISTS);
    r = com_transaccion();
    if (r < 0) {
        return -1;
    }
    if (r != RESP_OK) {
        mostrar_aviso(com_msg->mensaje, PAR_ERROR);
        return 0;
    }
    for (linea = strtok_r(com_msg->datos, "\n", &guardar);
         linea != NULL && n < MAX_PLAYLISTS_USR;
         linea = strtok_r(NULL, "\n", &guardar)) {

        char *fin = strchr(linea, ';');

        if (fin != NULL) {
            *fin = '\0';
        }
        copiar_cadena(nombres[n], LON_NOMBRE, linea);
        n++;
    }
    return n;
}

/* Deja elegir una playlist del cliente.
 * 1 = elegida (nombre en "nombre"), 0 = cancelo o no tiene playlists, -1 = conexion perdida */
static int elegir_playlist(char *nombre, size_t tam)
{
    char nombres[MAX_PLAYLISTS_USR][LON_NOMBRE];
    char marcada[LON_NOMBRE] = "";
    const char *punteros[MAX_PLAYLISTS_USR];
    EstadoMenu estado = {0, 0};
    int elegida = 0;

    for (;;) {
        int n, i;

        com_automatico(elegida == MENU_RECARGAR);
        n = leer_nombres_playlists(nombres);
        com_automatico(0);
        if (n < 0) {
            return -1;
        }
        if (n == 0) {
            mostrar_aviso("No tienes playlists. Crea una primero.", PAR_ERROR);
            return 0;
        }
        for (i = 0; i < n; i++) {
            punteros[i] = nombres[i];
            if (strcmp(nombres[i], marcada) == 0) {
                estado.marcada = i;
            }
        }

        elegida = menu_opciones_auto("Agregar a playlist", "Elige la playlist",
                                     punteros, n, &estado);
        if (elegida == MENU_RECARGAR) {
            copiar_cadena(marcada, sizeof(marcada), nombres[estado.marcada]);
            continue;
        }
        if (elegida < 0) {
            return 0;
        }
        copiar_cadena(nombre, tam, nombres[elegida]);
        return 1;
    }
}

void mostrar_compras(void)
{
    Compra lista[MAX_COMPRAS];
    char etiquetas[MAX_COMPRAS][100];
    const char *punteros[MAX_COMPRAS + 1];      /* + "Regresar" */
    EstadoMenu estado = {0, 0};
    int anteriores = 0;
    int sel = 0;

    for (;;) {
        char playlist[LON_NOMBRE];
        int n, i, r;

        com_automatico(sel == MENU_RECARGAR);
        n = cargar_compras(lista, MAX_COMPRAS);
        com_automatico(0);
        if (n < 0) {
            return;
        }
        for (i = 0; i < n; i++) {
            snprintf(etiquetas[i], sizeof(etiquetas[i]), "%-26.26s %-18.18s %.10s",
                     lista[i].titulo, lista[i].artista, lista[i].fecha);
            punteros[i] = etiquetas[i];
        }
        punteros[n] = "< Regresar";
        if (sel == MENU_RECARGAR && estado.marcada == anteriores) {
            estado.marcada = n;                  /* seguia sobre "Regresar" */
        }
        anteriores = n;

        /* Aunque este vacia se queda abierta: puede llegar una compra de otra terminal */
        sel = menu_opciones_auto("Mis compras",
                                 n > 0 ? "ENTER: agregar la cancion a una playlist"
                                       : "Aun no has comprado canciones",
                                 punteros, n + 1, &estado);
        if (sel == MENU_RECARGAR) {
            continue;
        }
        if (sel < 0 || sel == n) {
            return;
        }

        r = elegir_playlist(playlist, sizeof(playlist));
        if (r < 0) {
            return;
        }
        if (r == 0) {
            continue;
        }

        com_preparar(ACC_AGREGAR_A_PL);
        copiar_cadena(com_msg->texto, sizeof(com_msg->texto), playlist);
        com_msg->arg = lista[sel].id;
        r = com_transaccion();
        if (r < 0) {
            return;
        }
        mostrar_aviso(com_msg->mensaje, r == RESP_OK ? PAR_EXITO : PAR_ERROR);
    }
}
