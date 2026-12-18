#ifndef DEVICES_H__
#define  DEVICES_H__

#define BUFF_SIZE 6

struct keyboard_buffer {
    char buffer[BUFF_SIZE];
    int head;
    int tail;
    int count;
};

extern struct list_head blocked;
extern struct keyboard_buffer kb_buff;
extern int kb_wanted;

// Proceso que tiene el turno del teclado (dentro de read), o NULL si no hay.
// Puede estar ejecutándose, en la readyqueue o en 'blocked' esperando teclas.
// Los demás lectores esperan su turno en 'blocked', por orden de llegada.
struct task_struct;
extern struct task_struct *lector_actual;

// Da el turno del teclado al primero que espera en 'blocked' (o a nadie)
void pasar_turno_teclado(void);


int sys_write_console(char *buffer,int size);

int bufferIsEmpty();

int bufferIsFull();

// añade un caraceter al buffer del teclado en la posicion de head y actualiza head y count. Devuelve 0 si
// se ha añadido correctamente, -1 si el buffer esta lleno. 
int addToBuffer(char c);

// lee del buffer del teclado en la posicion de tail y actualiza tail y count. Retorna el nombre de caracteres 
// leidos (0 si esta vacio). Si se lee algun caracter.
int readFromBuffer(char* b, int maxchars);

#endif /* DEVICES_H__*/



