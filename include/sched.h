/*
 * sched.h - Estructures i macros pel tractament de processos
 */

#ifndef __SCHED_H__
#define __SCHED_H__

#include <list.h>
#include <types.h>
#include <mm_address.h>
#include <devices.h>

extern struct list_head readyqueue; //variable global
extern struct task_struct * init_task;
extern struct task_struct * idle_task;


#define KERNEL_STACK_SIZE	1024
#define QUANTUM			20

enum state_t { ST_RUN, ST_READY, ST_BLOCKED };
struct sem;

struct task_struct {
  int PID;			/* Process ID. This MUST be the first field of the struct. */
  page_table_entry * dir_pages_baseAddr;
  struct list_head list; // es el enganche para poner a la cola de planificación al proceso
  struct list_head threads; // enlaza en lista circular threads que compartan espacio de direcciones
  unsigned long kernel_esp;
  int quantum; // ticks que le corresponden en cada turno
  enum state_t state;
  struct sem *sem_waiting; // semáforo en el que está bloqueado el proceso o NULL
  int sem_result; // return de sem_wait
};

union task_union {
  struct task_struct task;
  unsigned long stack[KERNEL_STACK_SIZE];    /* pila de sistema, per procés */
};


#define KERNEL_ESP(t)       	(DWord) &(t)->stack[KERNEL_STACK_SIZE]

extern char initial_stack[KERNEL_STACK_SIZE];
#define INITIAL_ESP             (DWord) &initial_stack[KERNEL_STACK_SIZE]

// Inicializa  losd atos del proceso inicial
void init_task1(void);

// Inicializa los datos del proceso idle
void init_idle(void);

//Inicializa la readyqueue vacía
void init_sched(void);

struct task_struct * current();

page_table_entry * get_PT (struct task_struct *t) ;

page_table_entry * get_DIR (struct task_struct *t) ;

//Devuelve el PCB que contiene el enganche de lista 'l'
struct task_struct *list_head_to_task_struct(struct list_head *l);

// Cambia la ejecución al proceso 'new' 
void task_switch(union task_union *new);

/* Cambia la pila de sistema, CR3 y la pila al proceso 'new' */
void inner_task_switch(union task_union *new);

// Guarda el EBP actual en esp_to_save y pasa a la pila esp_new 
void aux_inner_task_switch(unsigned long *esp_to_save, unsigned long esp_new);

int get_quantum(struct task_struct *t);
void set_quantum(struct task_struct *t, int new_quantum);

void update_sched_data_rr(void);
int needs_sched_rr(void);
void update_process_state_rr(struct task_struct *t, struct list_head *dst_queue);
void sched_next_rr(void);

// ticks que le quedan al proceso en ejecución (sched.c)
extern int quantum_left;
void schedule(void);

#endif  /* __SCHED_H__ */
