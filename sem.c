/*
 * sem.c
 */

#include "include/sem.h"
#include <sem.h>
#include <sched.h>
#include <errno.h>

struct sem sems[NR_SEMS]; // semaforos de usuario

// inicializar un semaforo con su count y su owner
void sem_init_k(struct sem *s, int value, int owner)
{
    s->in_use = 1;
    s->count = value;
    s->owner = owner;
    INIT_LIST_HEAD(&s->blocked);
}

// despierta al primer thread bloqueado en 's'
// 'result' es lo que devolverá su semWait (0 o -EIDRM)
static void sem_despertar_first(struct sem *s, int result)
{
    struct task_struct *t = list_head_to_task_struct(list_first(&s->blocked));
    t->sem_waiting = NULL;
    t->sem_result = result;
    update_process_state_rr(t, &readyqueue); // lo saca de s->blocked
}

// decrementa el contador, si queda negativo bloquea el actual
// devuelve 0 en una ejecución normal, si el semáforo se destruye
// mientras esperaba devuelve -EIDRM
int sem_wait_k(struct sem *s)
{
    if (--(s->count) >= 0) return 0;

    struct task_struct *t = current();
    t->sem_waiting = s;
    update_process_state_rr(t, &s->blocked); // añadimos a la cola del semáforo
    sched_next_rr();
    // sem signal o sem destroy pueden hacer que devuelva
    return t->sem_result;
}

void sem_signal_k(struct sem *s)
{
    // comprobamos si hay alguien esperando
    if (++(s->count) <= 0 && !list_empty(&s->blocked)) sem_despertar_first(s,0);
}

void sem_destroy_k(struct sem *s)
{
    // tratamos como un error eliminar un semaforo donde hay pcbs
    // esperando
    while (!list_empty(&s->blocked)) sem_despertar_first(s, -EIDRM);
    s->in_use = 0;
}

void sem_destroy_owned(int owner)
{
    int i;
    for (i = 0; i < NR_SEMS; i++)
        if (sems[i].in_use && sems[i].owner == owner) sem_destroy_k(&sems[i]);

}

// traducir un ID de usuario a su semáforo
static struct sem *get_user_sem(int semid)
{

    if (semid < SEM_USER_BASE || semid >= SEM_USER_BASE + NR_SEMS) return NULL;
    struct sem *s = &sems[semid - SEM_USER_BASE];
    return s->in_use ? s : NULL;
}

// syscalls necesitan acceder a variables locales en este fichero

/*
 * sys_semCreate - crea un semáforo
 *
 * Dado un valor inicial que determinará el número de PCBs que
 * podrán acceder al recurso, comprovamos que este valor sea
 * positivo o zero y buscamos en la tabla de semáforos una
 * entrada libre para el semáforo. Devolvemos el identificador
 * del semáforo.
 */
int sys_semCreate(int initial_value)
{
    int i;
    if (initial_value < 0) return -EINVAL; // no té sentit

    for (i = 0; i< NR_SEMS; ++i){
        if (!sems[i].in_use) {
            sem_init_k(&sems[i], initial_value, current()->PID);
            return SEM_USER_BASE + i;
        }
    }

    return -ENOSPC; // tabla llena
}

int sys_semWait(int semid)
{
    struct sem *s = get_user_sem(semid);
    if (s == NULL) return -EINVAL;
    return sem_wait_k(s);
}

int sys_semSignal(int semid)
{
    struct sem *s = get_user_sem(semid);
    if (s == NULL) return -EINVAL;
    sem_signal_k(s);
    return 0;
}

int sys_semDestroy(int semid)
{
    struct sem *s = get_user_sem(semid);
    if (s == NULL) return -EINVAL;
    if (s->owner != current()->PID) return -EPERM; // solo lo puede ejecutar el creador
    sem_destroy_k(s);
    return 0;
}




