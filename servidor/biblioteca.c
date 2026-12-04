#include <stdio.h>
#include <string.h>

#include "biblioteca.h"
#include "respuesta.h"

/* Formato: id;titulo;artista;album;genero;duracion;precio[;AAAA-MM-DD HH:MM]
 * El ultimo campo es opcional: es el momento en que se lanza la cancion,
 * "AAAA-MM-DD HH:MM" (o solo "AAAA-MM-DD") */
#define ARCH_CANCIONES "datos/canciones.txt"

static int leer_linea(const char *linea, CancionSrv *c)
{
    memset(c, 0, sizeof(*c));
    return sscanf(linea, "%d;%63[^;];%63[^;];%63[^;];%63[^;];%9[^;];%lf;%16[0-9: -]",
                  &c->id, c->titulo, c->artista, c->album, c->genero,
                  c->duracion, &c->precio, c->fecha) >= 7;
}

int biblioteca_buscar(int id, CancionSrv *salida)
{
    FILE *archivo = fopen(ARCH_CANCIONES, "r");
    char linea[512];
    CancionSrv c;
    int encontrada = 0;

    if (archivo == NULL) {
        return 0;
    }
    while (fgets(linea, sizeof(linea), archivo)) {
        if (leer_linea(linea, &c) && c.id == id) {
            *salida = c;
            encontrada = 1;
            break;
        }
    }
    fclose(archivo);
    return encontrada;
}

int biblioteca_buscar_disponible(int id, CancionSrv *salida)
{
    return biblioteca_buscar(id, salida) && !fecha_es_futura(salida->fecha);
}

void srv_biblioteca(Mensaje *m, const Sesion *s)
{
    FILE *archivo;
    char linea[512];
    char fila[512];
    CancionSrv c;
    int total = 0;

    if (!s->logueado) {
        resp_error(m, "Inicia sesion primero");
        return;
    }

    archivo = fopen(ARCH_CANCIONES, "r");
    if (archivo == NULL) {
        resp_error(m, "No se pudo abrir la biblioteca");
        return;
    }

    while (total < MAX_BIBLIOTECA && fgets(linea, sizeof(linea), archivo)) {
        if (!leer_linea(linea, &c)) {
            continue;
        }
        /* El administrador ve todas; el cliente solo las ya lanzadas */
        if (!s->es_admin && fecha_es_futura(c.fecha)) {
            continue;
        }
        /* La fecha de lanzamiento solo se le envia al administrador */
        snprintf(fila, sizeof(fila), "%d;%.63s;%.63s;%.63s;%.63s;%.9s;%.2f;%.16s\n",
                 c.id, c.titulo, c.artista, c.album, c.genero,
                 c.duracion, c.precio, s->es_admin ? c.fecha : "");
        if (datos_agregar(m, fila) != 0) {
            break;
        }
        total++;
    }
    fclose(archivo);

    resp_ok(m, "OK");
}

int biblioteca_cargar(CancionSrv *lista, int max)
{
    FILE *archivo = fopen(ARCH_CANCIONES, "r");
    char linea[512];
    CancionSrv c;
    int n = 0;

    if (archivo == NULL) {
        return 0;
    }
    while (n < max && fgets(linea, sizeof(linea), archivo)) {
        if (leer_linea(linea, &c)) {
            lista[n++] = c;
        }
    }
    fclose(archivo);
    return n;
}

int biblioteca_guardar(const CancionSrv *lista, int n)
{
    FILE *archivo = fopen(ARCH_CANCIONES, "w");
    int i;

    if (archivo == NULL) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        fprintf(archivo, "%d;%s;%s;%s;%s;%s;%.2f%s%s\n",
                lista[i].id, lista[i].titulo, lista[i].artista,
                lista[i].album, lista[i].genero, lista[i].duracion,
                lista[i].precio,
                lista[i].fecha[0] != '\0' ? ";" : "", lista[i].fecha);
    }
    fclose(archivo);
    return 0;
}