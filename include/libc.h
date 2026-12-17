/*
 * libc.h - macros per fer els traps amb diferents arguments
 *          definició de les crides a sistema
 */
 
#ifndef __LIBC_H__
#define __LIBC_H__

void itoa(int a, char *b);

int strlen(char *a);

// Escribe 'size' bytes de 'buffer' en el descriptor 'fd'; devuelve los bytes escritos o -1 
int write(int fd, char *buffer, int size);

// Escribe 'msg' seguido del texto del error guardado en errno 
void perror(char *msg);

// Devuelve los ticks de reloj transcurridos desde el arranque 
int gettime(void);

// Devuelve el PID del proceso
int getpid(void);

// Crea un proceso hijo; devuelve su PID al padre, 0 al hijo o -1 si falla
int fork(void);

// Destruye el proceso que la llama
void exit(void);

int read(char* b, int maxchars);

// Reserva una región de al menos num_bytes consecutivos; devuelve su dirección o NULL (0) si falla
char *malloc(int num_bytes);

// Libera una región obtenida con malloc; devuelve 0 o -1 si falla
int free(char *region);

// Crea un thread que ejecuta function con la pila cuya cima es 'stack'.
// Es obligatorio que el thread se libere con exit_thread.
// Devuelve su PID o -1 si falla.
int create_thread(void (*function)(void *), void * arg, void *stack);

// Destruye el thread que la llama
void exit_thread(void);

// Crea un semáforo con contador inicial initial_value y
// devuelve su ID o -1
int semCreate(int initial_value);

//Decrementa el contador; si queda negativo, bloquea. Devuelve 0 o -1
// (errno == EIDRM si el semáforo se destruye mientras espera)
int semWait(int semid);

// Incrementa el contador y despierta al primer bloqueado;
// devuelve 0 o -1
int semSignal(int semid);

// Destruye el semáforo (Sólo lo puede ejecutar el thread que ha
// creado el semáforo) devuelve 0 o -1
int semDestroy(int semid);

#endif  /* __LIBC_H__ */
