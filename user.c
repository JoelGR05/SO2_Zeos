#include <libc.h>

int pid, result1, result2;

int add(int par1, int par2) {
  return (par1+par2);
}

int addAsm(int a, int b);

char buf[20];

/* write no acepta direcciones del heap (access_ok), así que se copia a un
   buffer local antes de escribir */
void print_heap(char *p, int n) {
  char tmp[32];
  int i;
  for (i = 0; i < n && i < 32; i++) tmp[i] = p[i];
  write(1, tmp, i);
}

void print_int(int v) {
  char s[12];
  itoa(v, s);
  write(1, s, strlen(s));
}

int __attribute__ ((__section__(".text.main")))
  main(void)
{
  int i;

  // 1) malloc + escribir y leer (5000 bytes + cabecera = 2 paginas)
  char *p = malloc(5000);
  if (p == 0) write(1, "FALLO malloc\n", 13);
  for (i = 0; i < 5000; i++) p[i] = 'A' + (i % 26);
  write(1, "1) p: ", 6); print_heap(p, 10);          // ABCDEFGHIJ
  write(1, " fin: ", 6); print_heap(p + 4990, 10);
  write(1, "\n", 1);

  // 2) Herencia en el fork: copia, no memoria compartida
  if (fork() == 0) {
    write(1, "2) hijo ve: ", 12); print_heap(p, 10);  // ABCDEFGHIJ
    p[0] = 'Z';                                       // solo cambia la suya
    write(1, " hijo cambia a: ", 16); print_heap(p, 1);
    write(1, "\n", 1);
    exit();
  }
  for (volatile int j = 0; j < 10000000; j++);        // espera al hijo
  write(1, "   padre sigue viendo: ", 23); print_heap(p, 1);   // A
  write(1, "\n", 1);

  // 3) free y reutilizacion del hueco
  char *q = malloc(100);
  free(p);
  char *r = malloc(100);                              // debe reutilizar el de p
  write(1, "3) reutiliza hueco (1=si): ", 27); print_int(r == p);
  write(1, "\n", 1);

  // 4) Errores
  if (malloc(0) == 0)           write(1, "4) OK malloc(0) -> NULL\n", 24);
  free(r);
  if (free(r) < 0)              write(1, "   OK doble free rechazado\n", 27);
  if (free(0) < 0)              write(1, "   OK free(NULL) rechazado\n", 27);
  if (free(q + 16) < 0)         write(1, "   OK free a mitad rechazado\n", 29);
  if (malloc(4096 * 2000) == 0) write(1, "   OK malloc enorme -> NULL\n", 28);

  // 5) Sin limite de regiones: muchos mallocs pequenos
  int n = 0;
  while (n < 100 && malloc(1) != 0) n++;
  write(1, "5) mallocs pequenos (100=sin limite): ", 38); print_int(n);
  write(1, "\n", 1);

  while (1) {}
}
