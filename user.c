#include <libc.h>

/*
 *
 * La nave '>' está a la izquierda: se mueve con W/S y dispara con D.
 * Los enemigos '@' aparecen por la derecha y avanzan hacia la nave.
 *   - Bala contra enemigo: +1 punto.
 *   - Enemigo que llega a la columna de la nave: -1 vida.
 *   - Sin vidas o pulsando Q se acaba el juego.
 *
 * Qué se usa de cada milestone:
 *   - read:         el thread de teclado lee las teclas de una en una.
 *   - malloc/free:  cada bala y cada enemigo es un 'struct objeto' del heap.
 *   - pantalla:     ESC[fila;colH (cursor), ESC[texto;fondom (color),
 *                   ESC[P (borrar un carácter) y ESC[2J (borrar la pantalla).
 *   - threads:      un thread lee el teclado, el principal mueve y dibuja.
 *   - semáforos:    'mutex' protege lo compartido entre los dos threads y
 *                   'sem_fin' avisa de que el thread de teclado ha terminado.
 */


#define FILA_MARCADOR   0
#define FILA_MIN        2     // primera fila donde se juega
#define FILA_MAX        23    // última fila donde se juega
#define COL_NAVE        2
#define COL_MAX         78    // la 79 no se usa: printc saltaría de línea

#define VIDAS_INICIALES        3
#define FRAMES_POR_PASO        3    // los enemigos avanzan una casilla cada 3 frames
#define FRAMES_ENTRE_ENEMIGOS  15   // aparece un enemigo nuevo cada 15 frames

// Colores: ESC[texto;fondom
#define COLOR_NORMAL    "\x1b[7;0m"
#define COLOR_NAVE      "\x1b[10;0m"
#define COLOR_BALA      "\x1b[14;0m"
#define COLOR_ENEMIGO   "\x1b[12;0m"
#define COLOR_MARCADOR  "\x1b[15;0m"
#define COLOR_AVISO     "\x1b[15;4m"



enum tipo { BALA, ENEMIGO };

struct objeto {
  enum tipo tipo;
  int fila, col;
  int destruido;          // se libera al final del frame
  struct objeto *sig;
};

struct objeto *objetos = 0;   // balas y enemigos, todos en la misma lista
int fila_nave = (FILA_MIN + FILA_MAX) / 2;
int puntos = 0;
int vidas = VIDAS_INICIALES;
int frame = 0;



char pila_teclado[4096];
int mutex;                    // protege 'tecla' y 'fin'
int sem_fin;                  // el thread de teclado hace signal al acabar
volatile char tecla = 0;      // última tecla pulsada, 0 si no hay ninguna
volatile int fin = 0;         // 1 cuando el juego ha acabado



// Lee teclas y deja la última en 'tecla'. Acaba con Q o cuando el juego
// ya ha terminado.
void hilo_teclado(void *arg)
{
  char c;
  int seguir = 1;

  while (seguir) {
    read(&c, 1);                      // se bloquea hasta que hay una tecla

    semWait(mutex);
    tecla = c;
    seguir = (c != 'q' && !fin);
    semSignal(mutex);
  }

  semSignal(sem_fin);
  exit_thread();
}

// Devuelve la última tecla pulsada (0 si no hay) y la marca como leída
char coger_tecla(void)
{
  char c;

  semWait(mutex);
  c = tecla;
  tecla = 0;
  semSignal(mutex);

  return c;
}


// Todo lo de un frame se acumula en 'pantalla' y se escribe con un solo
// write en mostrar(). Así no se ve a medias.

char pantalla[4096];
int pantalla_len = 0;

void escribir(char *texto)
{
  while (*texto && pantalla_len < (int) sizeof(pantalla))
    pantalla[pantalla_len++] = *texto++;
}

void escribir_numero(int n)
{
  char texto[12];
  itoa(n, texto);
  escribir(texto);
}

void escribir_en(int fila, int col, char *texto)
{
  escribir("\x1b[");
  escribir_numero(fila);
  escribir(";");
  escribir_numero(col);
  escribir("H");
  escribir(texto);
}

void mostrar(void)
{
  write(1, pantalla, pantalla_len);
  pantalla_len = 0;
}



void crear_objeto(enum tipo tipo, int fila, int col)
{
  struct objeto *o = (struct objeto *) malloc(sizeof(struct objeto));
  if (o == 0) return;                 // sin memoria: no se crea

  o->tipo = tipo;
  o->fila = fila;
  o->col = col;
  o->destruido = 0;
  o->sig = objetos;
  objetos = o;
}

// Libera los objetos marcados como destruidos
void liberar_destruidos(void)
{
  struct objeto **p = &objetos;

  while (*p) {
    struct objeto *o = *p;
    if (o->destruido) {
      *p = o->sig;                    // se quita de la lista
      free((char *) o);
    }
    else p = &o->sig;
  }
}

void liberar_todos(void)
{
  struct objeto *o;
  for (o = objetos; o; o = o->sig) o->destruido = 1;
  liberar_destruidos();
}

// Generador de números aleatorios 
unsigned int semilla = 1;

int aleatorio(int max)
{
  semilla = semilla * 1103515245 + 12345;
  return (semilla >> 16) % max;
}


// Borra la nave y los objetos de donde están, antes de moverlos.
// ESC[P borra el carácter que hay en la posición del cursor.
#define BORRAR_CARACTER "\x1b[P"

void borrar(void)
{
  struct objeto *o;

  escribir(COLOR_NORMAL);
  escribir_en(fila_nave, COL_NAVE, BORRAR_CARACTER);
  for (o = objetos; o; o = o->sig) escribir_en(o->fila, o->col, BORRAR_CARACTER);
}

void mover_nave(char c)
{
  if (c == 'w' && fila_nave > FILA_MIN) fila_nave--;
  if (c == 's' && fila_nave < FILA_MAX) fila_nave++;
  if (c == 'd') crear_objeto(BALA, fila_nave, COL_NAVE + 1);
}

// Las balas avanzan cada frame y los enemigos cada FRAMES_POR_PASO
void mover_objetos(void)
{
  struct objeto *o;

  for (o = objetos; o; o = o->sig) {
    if (o->tipo == BALA) {
      o->col++;
      if (o->col > COL_MAX) o->destruido = 1;          // ha salido de la pantalla
    }
    else if (frame % FRAMES_POR_PASO == 0) {
      o->col--;
      if (o->col <= COL_NAVE) {                        // ha llegado a la nave
        o->destruido = 1;
        vidas--;
      }
    }
  }
}

void crear_enemigos(void)
{
  if (frame % FRAMES_ENTRE_ENEMIGOS == 0)
    crear_objeto(ENEMIGO, FILA_MIN + aleatorio(FILA_MAX - FILA_MIN + 1), COL_MAX);
}

// Una bala y un enemigo chocan si están en la misma fila y a distancia
// 1 como mucho (si no, podrían cruzarse sin tocarse)
int chocan(struct objeto *bala, struct objeto *enemigo)
{
  int distancia = bala->col - enemigo->col;
  return bala->fila == enemigo->fila && distancia >= -1 && distancia <= 1;
}

void comprobar_choques(void)
{
  struct objeto *bala, *enemigo;

  for (bala = objetos; bala; bala = bala->sig) {
    if (bala->tipo != BALA || bala->destruido) continue;

    for (enemigo = objetos; enemigo; enemigo = enemigo->sig) {
      if (enemigo->tipo != ENEMIGO || enemigo->destruido) continue;

      if (chocan(bala, enemigo)) {
        bala->destruido = 1;
        enemigo->destruido = 1;
        puntos++;
        break;                        // esta bala ya no sigue
      }
    }
  }
}

void dibujar(void)
{
  struct objeto *o;

  for (o = objetos; o; o = o->sig) {
    if (o->tipo == BALA) escribir_en(o->fila, o->col, COLOR_BALA "-");
    else                 escribir_en(o->fila, o->col, COLOR_ENEMIGO "@");
  }
  escribir_en(fila_nave, COL_NAVE, COLOR_NAVE ">");

  escribir_en(FILA_MARCADOR, 0, COLOR_MARCADOR "PUNTOS: ");
  escribir_numero(puntos);
  escribir("  VIDAS: ");
  escribir_numero(vidas);
  escribir("   W/S mover  D disparar  Q salir");

  mostrar();
}



void esperar_siguiente_frame(void)
{
  int t = gettime();
  while (gettime() == t);              // un frame por tick de reloj
  frame++;
}

// Avisa al thread de teclado y espera a que acabe. Si no se ha salido con Q
// está bloqueado en read y necesita una última tecla.
void terminar(int salir_con_q)
{
  semWait(mutex);
  fin = 1;
  semSignal(mutex);

  escribir_en(12, 30, COLOR_AVISO " GAME OVER - PUNTOS: ");
  escribir_numero(puntos);
  escribir(" ");
  if (!salir_con_q) escribir_en(13, 30, " Pulsa una tecla ");
  escribir(COLOR_NORMAL);
  mostrar();

  semWait(sem_fin);

  liberar_todos();
  semDestroy(mutex);
  semDestroy(sem_fin);
}

void juego(void)
{
  char c = 0;

  mutex = semCreate(1);
  sem_fin = semCreate(0);
  create_thread(hilo_teclado, 0, pila_teclado + sizeof(pila_teclado));

  semilla = gettime();

  escribir(COLOR_NORMAL "\x1b[2J"); // borrar pantalla

  while (vidas > 0) {
    esperar_siguiente_frame();

    c = coger_tecla();
    if (c == 'q') break;

    borrar();
    mover_nave(c);
    mover_objetos();
    crear_enemigos();
    comprobar_choques();
    liberar_destruidos();
    dibujar();
  }

  terminar(c == 'q');
}

int __attribute__ ((__section__(".text.main")))
  main(void)
{
  juego();
  while (1) {}
}
