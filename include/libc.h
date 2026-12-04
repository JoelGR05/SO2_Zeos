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

#endif  /* __LIBC_H__ */
