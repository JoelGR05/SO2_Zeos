#include <libc.h>
#include <errno.h>

extern int errno;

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

// funciones pruebas threads

#define NHILOS 4

char pila_a[4096];
char pila_b[4096];
char pilas[NHILOS][4096];

volatile int compartida = 0;
volatile int pid_hilo = 0;

char *volatile heap_main = 0;
char *volatile heap_hilo = 0;

// Espera activa de ticks 
void espera(int ticks)
{
	int inicio = gettime();
	while(gettime() - inicio < ticks);
}

void hilo_basico(void *arg)
{
	pid_hilo = getpid();
	compartida = 42;
	exit_thread();
}

// reserva en la tabla de usuario compartida y lee lo que escribió el main
void hilo_heap(void *arg)
{
	char *q = malloc(100);
	q[0] = heap_main[0] + 1;
	heap_hilo = q;
	exit_thread();
}


volatile int resultado[NHILOS];

// copia id  en su propia pila incrementa arrancados para notificar al main que puede crear
// el siguiente, almacena su resultado en su índice del vector respectivo. 
void hilo_cuenta(void *arg)
{
	int id = (int) arg; // aquí comprobamos que efectivamente
                        // el argumento se recibe
	int i, suma = 0;
	for (i = 0; i < 1000000; i++) suma += id + 1;
	resultado[id] = suma;
	exit_thread();
}

// comportamiento de fork desde un thread
volatile int valor_fork = 1;
volatile int fork_hecho = 0;

void hilo_fork(void *Arg)
{
	int r = fork();
	if (r == 0) {
		valor_fork = 2;
		print("OK hijo del fork hecho desde un thread: vivo\n");
		exit();
	}
	if (r < 0) perror("ERRROR: fork desde thread\n");
	fork_hecho = 1;
	exit_thread();
}

volatile int ciclos = 0;

void hilo_empty(void *arg)
{
	ciclos++;
	exit_thread();
}

// exit mata a todos los threads
void hilo_infinito(void *arg)
{
	while(1);
}

// el main hace exit thread pero este thread continua
char * volatile msg_heap = 0;

void hilo_continua(void *arg)
{
	espera(100); // tiempo apra que main haga exit_thread
	print(msg_heap); // si se ha liberado el heap saldrá basura
	exit_thread(); // liberar el último thread
}

// matar thread bloqueado en read
void hilo_read(void *Arg)
{
	char b[5];
	read(b,5); // se bloquea con kb_wanted = 5;
	print("ERROR lector que han matado ha leído");
	exit_thread();
}

void test_threads(void)
{
	int i,r;
	
	// TEST1: thread basico, se ejecuta commparte variable globales y tiene su propio PID
	r = create_thread(hilo_basico, 0, &pila_a[4096]);
	if (r < 0) perror("TEST1 create thread");
	while (compartida != 42);
	print("TEST1 OK thread ya ejecutado y memoria compartida\n");
	if (r == pid_hilo && r != getpid()) print ("OK PID propio y devuelto por create_thread\n");
	else print("ERROR PID del thread\n");

	// TEST2: heap compartido en los dos sentidos, con la pila del thread en el heap
	heap_main = malloc(100);
	heap_main[0] = 'M';
	char *pila_heap = malloc(4096);
	if (create_thread(hilo_heap, 0, pila_heap + 4096) < 0) perror("TEST2 create_thread");
	while (heap_hilo == 0);
	if (heap_hilo[0] == 'N') print("TEST2 0K heap compartido en ambas direcciones\n");
	else print("TEST2 ERROR fallo en el heap compartido");

	// TEST3: varios threads a la vez: pilas independientes y planificación entre ellos
	for (i = 0; i < NHILOS; ++i) {
		resultado[i] = 0;
		if (create_thread(hilo_cuenta, (void *) i, &pilas[i][4096]) < 0) perror("TEST3 create_thread");
	}
	for (i = 0; i < NHILOS; i++) while (resultado[i] == 0);
	for (i = 0; i < NHILOS; i++) if (resultado[i] != (i + 1) * 1000000) break;
	if (i == NHILOS) print("TEST3 OK 4 threads a la vez con pilas propias\n");
	else {
		print("TEST3 ERROR resultado del thread ");
		print_int(i);
		print("\n");
	}

	// TEST4: COMPROVACIÓN ERRORES
	if (create_thread(0, 0, &pila_b[4096]) < 0 && errno == EINVAL) print ("TEST4 OK funcion NULL da EINVAL");
	else print("TEST4 ERROR funcion NULL\n");

	if (create_thread(hilo_basico, 0, 0) < 0 && errno == EFAULT) print("TEST4 OK pila null da EFAULT\n");
	else print("TEST4 ERROR pila NULL\n");

	if (create_thread(hilo_basico, 0, (void *) 0x10000) < 0 && errno == EFAULT) print("TEST4 0K pila en el kernel da EFAULT\n");
	else print("TEST4 ERROR pila en el kernel\n");

	if (create_thread(hilo_basico, 0, (char *) hilo_basico + 8) < 0 && errno == EFAULT) print("TEST4 OK pila en el codigo da EFAULT (no se permite escribir)\n");
	else print("TEST4 ERROR pila en el codigo\n");

	char * libre = malloc(100);
	free(libre);
    if (create_thread(hilo_basico, 0, libre + 100) < 0 && errno == EFAULT) print("TEST4 OK pila en memoria liberada da EFAULT\n");
    else print("TEST4 ERROR pila en memoria liberada\n");

    compartida = 0;
    if (create_thread(hilo_basico, 0, &pila_b[4095]) < 0) perror("pila desalineada");
    while (compartida != 42);
    print("TEST4 OK pila desalineada aceptada (se redondea)\n");

    // TEST5: fork desde un thread: el hijo copia la memoria sin compartirla y su exit()
    // no afecta a este proceso
    char *pila_fork = malloc(4096);
    if (create_thread(hilo_fork, 0, pila_fork + 4096) < 0) perror("TEST5 create_thread");
    while (fork_hecho == 0);
    espera(50);                      // deja acabar al hijo
    if (valor_fork == 1) print("TEST5 OK el hijo no comparte memoria con el padre\n");
    else print("TEST5 ERROR el hijo ha cambiado la memoria del padre\n");
    print("TEST5 OK el exit() del hijo no ha matado a este proceso\n");

    // TEST6: muchos threads, si no se libera el PCB en exit_thread() se acaban los marcos
    // se rotan pilas garantizando que
    for (i = 0; i < 2000; ++i) {
      if (create_thread(hilo_empty, 0, &pilas[i % NHILOS][4096]) < 0) {
        print("TEST6 ERROR create_thread en bucle iteración ");
        print_int(i);
        print("\n");
        break;
      }
      while(ciclos != i + 1);
    }
    if (i == 2000) print("TEST6 OK threads liberan su PCB\n");

    // TEST7: exit() mata a todos los threads del proceso y libera su memoria. Si
    // no funcionara bien se acabarían los marcos y fork fallaría
    for (i = 0; i < 50; i++) {
      r = fork();
      if (r == 0) {
        create_thread(hilo_infinito, 0, &pila_a[4096]);
        create_thread(hilo_infinito, 0, &pila_b[4096]);
        exit();
      }
      if (r < 0) {
        print("TEST7 ERROR fork en iteración ");
        print_int(i);
        print("\n");
        break;
      }
      if (i == 50) print ("TEST7 OK exit destruye todos los threads asociados al proceso\n");
    }

    //TEST8: main de un proceso hace exit_thread y el thread creado sigue vivo
    r = fork();
    if (r == 0) {
      char *m = "TEST8 OK el thread sigue vivo tras el exit_thread del main\n";
      msg_heap = malloc(100);
      for (i = 0; m[i]; i++) msg_heap[i] = m[i];
      msg_heap[i] = 0;
      create_thread(hilo_continua, 0, &pila_a[4096]);
      exit_thread(); // el thread creado responderá al test
    }
    espera(20);

    // por si el test anterior ha fallado limpiamos los marcos usados por el thread creado
    // anterior con un fork
    if (fork() == 0) exit();

    espera(200);

    // TEST9: matar a un thread bloqueado en el read pasa el turno a los siguientes lectores
    r = fork();
    if (r == 0) {
      create_thread(hilo_read, 0, &pila_a[4096]);
      espera(150); // esperar a que se encole
      exit(); // mata al lector
    }
    espera(60);
    print("TEST9: PULSAR UNA TECLA: ");
    pausa();
    print("\n OK read del padre ha avanzado\n");
    print ("FIN PRUEBAS THREADS\n");

}


volatile int sem_id, sem_fin;
volatile int contador_sc = 0;
volatile int hechos = 0;

/* 3) exclusión mutua: dos threads suman con una sección crítica */
void hilo_suma(void *arg)
{
  int i;
  for (i = 0; i < 10000; i++) {
    semWait(sem_id);
    int v = contador_sc;          // leer-sumar-escribir: no atómico
    contador_sc = v + 1;
    semSignal(sem_id);
  }
  semSignal(sem_fin);             // avisa al main de que ha acabado
  exit_thread();
}

/* 4) y 5) un thread espera en un semáforo a 0 */
volatile int resultado_wait = 0;
volatile int errno_wait = 0;

void hilo_espera(void *arg)
{
  resultado_wait = semWait((int) arg);
  errno_wait = errno;
  hechos++;
  exit_thread();
}

/* 6) el creador muere y su semáforo desaparece */
void hilo_crea_y_muere(void *arg)
{
  sem_id = semCreate(0);
  exit_thread();                  // debe destruir sem_id
}

void test_sems(void)
{
  int s, s2, r;

  // 1) creación: ID de usuario >= 100000
  s = semCreate(1);
  if (s >= 100000) print("SEM1 OK ID de usuario >= 100000\n");
  else { print("SEM1 ERROR ID "); print_int(s); print("\n"); }

  // 2) errores
  if (semCreate(-1) < 0 && errno == EINVAL) print("SEM2 OK valor inicial negativo -> EINVAL\n");
  else print("SEM2 ERROR valor negativo\n");
  if (semWait(5) < 0 && errno == EINVAL) print("SEM2 OK ID del sistema -> EINVAL\n");
  else print("SEM2 ERROR ID del sistema\n");
  if (semSignal(100000 + 63) < 0 && errno == EINVAL) print("SEM2 OK ID sin crear -> EINVAL\n");
  else print("SEM2 ERROR ID sin crear\n");
  semDestroy(s);
  if (semWait(s) < 0 && errno == EINVAL) print("SEM2 OK semaforo destruido -> EINVAL\n");
  else print("SEM2 ERROR semaforo destruido\n");

  // 3) exclusión mutua: el total debe ser exacto
  sem_id = semCreate(1);
  sem_fin = semCreate(0);
  contador_sc = 0;
  create_thread(hilo_suma, 0, &pilas[0][4096]);
  create_thread(hilo_suma, 0, &pilas[1][4096]);
  semWait(sem_fin);               // el main se bloquea: no gasta CPU
  semWait(sem_fin);
  if (contador_sc == 20000) print("SEM3 OK exclusion mutua (20000)\n");
  else { print("SEM3 ERROR total "); print_int(contador_sc); print("\n"); }
  semDestroy(sem_id);
  semDestroy(sem_fin);

  // 4) bloqueo y desbloqueo: el thread espera hasta el signal
  s = semCreate(0);
  hechos = 0;
  create_thread(hilo_espera, (void *) s, &pilas[0][4096]);
  espera(30);
  if (hechos == 0) print("SEM4 OK el thread esta bloqueado\n");
  else print("SEM4 ERROR el thread no se ha bloqueado\n");
  semSignal(s);
  while (hechos == 0);
  if (resultado_wait == 0) print("SEM4 OK semSignal lo despierta (semWait = 0)\n");
  else print("SEM4 ERROR resultado de semWait\n");

  // 5) destruir con un thread bloqueado: su semWait devuelve -1 y EIDRM
  hechos = 0;
  create_thread(hilo_espera, (void *) s, &pilas[0][4096]);
  espera(30);
  semDestroy(s);
  while (hechos == 0);
  if (resultado_wait < 0 && errno_wait == EIDRM) print("SEM5 OK destruir despierta con EIDRM\n");
  else print("SEM5 ERROR destruir con bloqueados\n");

  // 6) solo el creador destruye, y si muere su semáforo desaparece
  s2 = semCreate(0);
  sem_id = -1;
  create_thread(hilo_crea_y_muere, 0, &pilas[0][4096]);
  espera(30);
  if (semSignal(sem_id) < 0 && errno == EINVAL) print("SEM6 OK el semaforo del thread muerto ya no existe\n");
  else print("SEM6 ERROR el semaforo sobrevive a su creador\n");
  r = fork();
  if (r == 0) {
    if (semDestroy(s2) < 0 && errno == EPERM) print("SEM6 OK otro thread no puede destruirlo -> EPERM\n");
    else print("SEM6 ERROR destruido por otro thread\n");
    exit();
  }
  espera(30);

  // 7) exit() con un thread bloqueado en un semáforo: el contador se restaura
  r = fork();
  if (r == 0) {
    create_thread(hilo_espera, (void *) s2, &pilas[0][4096]);  // count: 0 -> -1
    espera(30);
    exit();                                                    // count: -1 -> 0
  }
  espera(60);
  semSignal(s2);           // count: 0 -> 1 (si no se restauró: -1 -> 0)
  semWait(s2);             // no debe bloquearse
  print("SEM7 OK exit() restaura el contador del semaforo\n");
  semDestroy(s2);

  print("Fin pruebas semaforos\n");
}

int __attribute__ ((__section__(".text.main")))
  main(void)
{
  test_sems();
  while (1) {}
}
