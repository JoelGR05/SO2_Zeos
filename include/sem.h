/*
 * sem.h - Header semáforos
 */

#ifndef __SEM_H__
#define __SEM_H__

#include <list.h>

#define NR_SEMS 64 // semáforos de usuario a la vez
// a partir de este identificador son semáforos de usuario
#define SEM_USER_BASE 100000

struct sem {
    int in_use; // indica si la entrada de la tabla está libre (0 == libre)
    int count; // valor del semáforo, si es negativo indica el número de threads bloqueados
    int owner; // PID del thread que lo creó
    struct list_head blocked; // threads bloqueados
};

// Funciones kernel
void sem_init_k(struct sem *s, int value, int owner);
int sem_wait_k(struct sem *s);
void sem_signal_k(struct sem *s);
void sem_destroy_k(struct sem *s);
void sem_destroy_owned(int owner);

#endif /* __SEM_H__ */
