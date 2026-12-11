#include <libc.h>

int pid, result1, result2;

int add(int par1, int par2) {
  return (par1+par2);
}

int addAsm(int a, int b);

char buf[20];

void print_int(int v) {
  char s[12];
  itoa(v, s);
  write(1, s, strlen(s));
}

/* Pruebas del milestone 3 (malloc/free) */
void test_malloc(void)
{
  int i;

  // 1) malloc + escribir y leer (5000 bytes + cabecera = 2 paginas)
  char *p = malloc(5000);   /*buffer local antes de escribir */
  if (p == 0) write(1, "FALLO malloc\n", 13);
  for (i = 0; i < 5000; i++) p[i] = 'A' + (i % 26);
  write(1, "1) p: ", 6); write(1, p, 10); // ABCDEFGHIJ
  write(1, " fin: ", 6); write(1, p + 4990, 10);
  write(1, "\n", 1);

  // 2) Herencia en el fork: copia, no memoria compartida
  if (fork() == 0) {
    write(1, "2) hijo ve: ", 12); write(1, p, 10);  // ABCDEFGHIJ
    p[0] = 'Z';                                       // solo cambia la suya
    write(1, " hijo cambia a: ", 16); write(1, p, 1);
    write(1, "\n", 1);
    exit();
  }
  for (volatile int j = 0; j < 10000000; j++);        // espera al hijo
  write(1, "   padre sigue viendo: ", 23); write(1, p, 1);   // A
  write(1, "\n", 1);

  // 3) free y reutilizacion del hueco
  char *q = malloc(100);
  free(p);
  char *r = malloc(100);  // debe reutilizar el de p
  write(1, "3) reutiliza hueco (1=si): ", 27); print_int(r == p);
  write(1, "\n", 1);

  // 4) Errores
  if (malloc(0) == 0)           write(1, "4) OK malloc(0) -> NULL\n", 24);
  free(r);
  if (free(r) < 0)              write(1, "   OK doble free rechazado\n", 27);
  if (free(0) < 0)              write(1, "   OK free(NULL) rechazado\n", 27);
  if (free(q + 16) < 0)         write(1, "   OK free a mitad rechazado\n", 29);
  if (malloc(4096 * 2000) == 0) write(1, "   OK malloc enorme -> NULL\n", 28);

  // 5) access_ok: write desde el heap valido, desde una region liberada no
  char *t = malloc(20);
  for (i = 0; i < 20; i++) t[i] = 'x';
  if (write(1, t, 0) == 0 && write(1, t, 20) == 20) write(1, "\n   OK write desde heap\n", 25);
  free(t);
  if (write(1, t, 20) < 0) write(1, "   OK write de region liberada -> error\n", 41);

  // 6) Sin limite de regiones: muchos mallocs pequenos
  int n = 0;
  while (n < 100 && malloc(1) != 0) n++;
  write(1, "6) mallocs pequenos (100=sin limite): ", 38); print_int(n);
  write(1, "\n", 1);

  }

void print(char *s)
{
  write(1, s, strlen(s));
}

void pausa(void)
{
  char c;
  read(&c, 1);
}

void test_screen(void)
{
  print("\x1b[7;0m\x1b[2J");   // gris sobre negro, borrar pantalla
  pausa();               
  print("1) Pantalla borrada, cursor en (0,0)");
  pausa();

  print("\x1b[5;10H2) Fila 5, columna 10");
  pausa();

  print("\x1b[7;10H\x1b[4;0m3) Rojo sobre negro ");
  pausa();
  print("\x1b[15;1mBlanco sobre azul");
  pausa();
  print("\x1b[14;2m Amarillo sobre verde \x1b[7;0m");
  pausa();

  print("\x1b[9;10H4) Borrar la X: [X]");
  pausa();
  print("\x1b[9;27H\x1b[P");                        // la X está en la columna 27
  pausa();

  print("\x1b[11;10H5) Secuencia partida en dos write: "); // comprobamos esto porque el sys_write escribe a trozos y llama a sys_write_console una vez por trozo
  pausa();
  print("\x1b[2;");                                  // primera mitad
  pausa();
  print("0mVERDE\x1b[7;0m");                         // segunda mitad
  pausa();

  print("\x1b[13;10H6) Fuera de rango (no se mueve): ");
  pausa();
  print("\x1b[99;99HOK");
  pausa();

  print("\x1b[15;10H7) Esquina abajo a la derecha ->");
  pausa();
  print("\x1b[24;79H*");
  pausa();
}

int __attribute__ ((__section__(".text.main")))
  main(void)
{
  test_malloc();
  while (1) {}
}
