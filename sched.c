/*
 * sched.c - initializes struct for task 0 anda task 1
 */

#include <sched.h>
#include <mm.h>
#include <io.h>
#include <hardware.h>
#include <interrupt.h>

char initial_stack[KERNEL_STACK_SIZE] __attribute__ ((aligned(4096))); // Space for the initial system stack

struct list_head readyqueue;

struct task_struct * init_task;
struct task_struct * idle_task;

int quantum_left; // ticks que le quedan al proceso en ejecución


void cpu_idle(void)
{
	__sti();
	while(1)
	{
	;
	}
}

/*
 * init_idle - crea el proceso idle (PID 0), que solo se ejecuta cuando no
 *             hay ningún otro proceso listo
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   nada
 *
 * Notas: debe llamarse después de init_task1, porque usa su tabla de sistema
 * y la paginación ya tiene que estar activa. Le prepara a mano la pila de
 * sistema para que el primer task_switch hacia él salte a cpu_idle.
 */
void init_idle(void)
{
	//Tabla de sistema ya creada por init_task1 (se comparte)
    page_table_entry *SPT = get_PT(init_task);

	//Directorio de idle
    int dir_frame = alloc_frame();
    page_table_entry *DirAddress = (page_table_entry *)(dir_frame << 12);

	// a diferencia de init_task1, se mapea antes porque no puedes escribir en un marco que no está en la tabla de sistema con la paginación activa.
    set_ss_pag(SPT, dir_frame, dir_frame, 0);
    clear_page_table(DirAddress);
    set_ss_pag(DirAddress, KERNEL_START >> 22, ((unsigned int)SPT) >> 12, 0);

	// PCB de idle: task_union con el task_struct y
    // la pila de sistema en el mismo marco. También se mapea antes de usarlo 
    int idle_frame = alloc_frame();
    union task_union *idle_p = (union task_union *)(idle_frame << 12);
    set_ss_pag(SPT, idle_frame, idle_frame, 0);
    idle_p->task.PID = 0;
	idle_p->task.sem_waiting = NULL;
	INIT_LIST_HEAD(&idle_p->task.threads);
    idle_p->task.dir_pages_baseAddr = DirAddress;
    idle_p->task.quantum = QUANTUM;
    idle_p->task.state = ST_RUN; // idle nunca entra en una cola, su estado no cambia

	//se deja como si idle hubiera sido expulsado de la CPU,
    // para que el primer cambio de contexto hacia él funcione igual que con cualquier otro proceso.
    // kernel_esp apunta a K-2 porque aux_inner_task_switch hace
    // esp = kernel_esp, popl %ebp (saca el 0) y ret (salta a cpu_idle)
    idle_p->stack[KERNEL_STACK_SIZE - 1] = (unsigned long) cpu_idle;
    idle_p->stack[KERNEL_STACK_SIZE - 2] = 0;
    idle_p->task.kernel_esp = (unsigned long) &idle_p->stack[KERNEL_STACK_SIZE - 2];

    idle_task = &idle_p->task;
}

/*
 * init_task1 - crea el proceso inicial (PID 1) y activa la paginación
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   nada
 *
 * Notas: crea la tabla de sistema que compartirán todos los procesos, su
 * tabla de usuario y su PCB, y prepara la entrada al
 * kernel (TSS y MSR 0x175). Debe llamarse antes de init_idle.
 */
void init_task1(void)
{
	// Directorio de páginas del proceso 
	int Dir = alloc_frame();
	page_table_entry *DirAddress = (page_table_entry *) (Dir << 12);
	clear_page_table(DirAddress);

	// Tabla de sistema (compartida por todos los procesos)
	int SMarco = alloc_frame();
	page_table_entry *STP = (page_table_entry *) (SMarco << 12);
	clear_page_table(STP);
	set_kernel_pages(STP);

	// Tabla de usuario: codigo y datos+pila (propia de cada proceso)
	int UMarco = alloc_frame();
	page_table_entry *UTP = (page_table_entry *) (UMarco << 12);
	clear_page_table(UTP);
	set_user_pages(UTP);

	//mapeo identidad (pagina logica = marco físico)del directorio de páginas del proceso, tabla de sistema y tabla de usuario
	set_ss_pag(STP, Dir, Dir, 0);
	set_ss_pag(STP, SMarco, SMarco, 0);
	set_ss_pag(STP, UMarco, UMarco, 0);

	// Entrada 0 del directorio -> tabla de sistema con permiso 0 (desde modo usuario no se puede acceder a la memoria del kernel).
	// Entrada 1 -> tabla de usuario, con permiso de usuario
	set_ss_pag(DirAddress, KERNEL_START >> 22, SMarco, 0);
	set_ss_pag(DirAddress, L_USER_START >> 22, UMarco, 1);


	// PCB es un task_union, así que el task_struct y
	// la pila de sistema del proceso comparten un único marco de 4 KB. 
	int p_frame = alloc_frame();
	union task_union *main_p = (union task_union *) (p_frame << 12);
	set_ss_pag(STP, p_frame, p_frame, 0);
	main_p->task.PID = 1;
	main_p->task.sem_waiting = NULL;
	INIT_LIST_HEAD(&main_p->task.threads);
	main_p->task.quantum = QUANTUM;
	main_p->task.state = ST_RUN;
	quantum_left = QUANTUM;

	// Es el inicio de la pila de sistema, direccion donde empieza la pila al entrar en el kernel desde usuario.
	DWord stack_pointer = (DWord) &main_p->stack[KERNEL_STACK_SIZE];
	tss.esp0 = stack_pointer; // para las syscalls, interrupciones y excepciones
	writeMSR(0x175, stack_pointer); // para sysenter
	main_p->task.dir_pages_baseAddr = DirAddress; 

	// el cr3 apunta al directorio de páginas del proceso inicial y despues se activa la paginación.
	set_cr3(DirAddress);
	set_pe_flag();
	
	init_task = &main_p->task;
}

/*
 * init_sched - inicializa la readyqueue vacía
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   nada
 *
 * Notas: debe llamarse antes de init_task1 e init_idle.
 */
void init_sched()
{
	INIT_LIST_HEAD(&readyqueue);
	INIT_LIST_HEAD(&blocked);

}

/* get_DIR - Returns the Page Directory address for task 't' */
page_table_entry * get_DIR (struct task_struct *t)
{
       return t->dir_pages_baseAddr;
}

/* get_PT - Returns the Page Table address for task 't' */
page_table_entry * get_PT (struct task_struct *t)
{
       return (page_table_entry *)(((unsigned int)(t->dir_pages_baseAddr->bits.pbase_addr))<<12);
}

/*
 * list_head_to_task_struct - devuelve el PCB que contiene un enganche de lista                           
 *
 * Parámetros:
 *   l: enganche 'list' de un task_struct 
 * Retorno:
 *   puntero al task_struct que contiene ese enganche
 *
 */
struct task_struct *list_head_to_task_struct(struct list_head *l) {
	return list_entry(l, struct task_struct, list);
}

/*
 * inner_task_switch - cambia la ejecución del proceso actual al proceso 'new'
 *
 * Parámetros:
 *   new: task_union del proceso que pasa a ejecutarse.
 *    
 * Retorno:
 *   nada
 *
 * Notas: cuando "vuelve", lo hace ya en el proceso 'new', en el punto donde
 * se quedó. El proceso actual continuará aquí cuando alguien vuelva a cambiar a él.
 */
void inner_task_switch(union task_union *new) {
	//pila de sistema del nuevo proceso.
	DWord stack_pointer = (DWord) &new->stack[KERNEL_STACK_SIZE];
	writeMSR(0x175, stack_pointer);
	tss.esp0 = stack_pointer;

	page_table_entry *dir = get_DIR(&new->task);
	set_cr3(dir); // apuntamos cr3 al directorio de páginas del nuevo proceso

	aux_inner_task_switch(&current()->kernel_esp, new->task.kernel_esp);

}

/*
 * schedule - política de planificación round robin; se llama en cada tick
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   nada
 *
 * Cada proceso ejecuta 'quantum' ticks seguidos. Al acabarse, si hay
 * otro proceso listo, el actual pasa al final de la readyqueue y entra el
 * primero de la cola. Si no hay nadie, sigue el actual con el quantum renovado.
 * idle nunca entra en la cola: solo se ejecuta cuando la cola está vacía.
 * La EOI ya se ha enviado en clk_handler. Si se enviara después, el cambio de
 * proceso la retrasaría y bloquearía los siguientes ticks.
 *
 *
 * update_process_state_rr - mueve un proceso a la cola de su nuevo estado
 *
 * Parámetros:
 *   t: proceso que cambia de estado
 *   dst_queue: cola de destino, o NULL si pasa a ejecutarse
 * Retorno:
 *   nada
 *
 * Notas: la cola en la que está un proceso indica su estado. Un proceso en
 * ejecución no está en ninguna, así que en ese caso no hay nada que borrar.
 *
 *
 * sched_next_rr - elige el siguiente proceso y le cede la CPU
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   nada
 *
 * Notas: toma el primero de la readyqueue, o idle si está vacía. Debe llamarse
 * después de actualizar el estado del proceso actual. Quien la llama solo
 * continúa cuando vuelve a tocarle la CPU. Si viene de sys_exit nunca puede.
 */


int get_quantum(struct task_struct *t)
{
	return t->quantum;
}

void set_quantum(struct task_struct *t, int new_quantum)
{
	t->quantum = new_quantum;
}

void update_sched_data_rr(void)
{
	--quantum_left;
}

int needs_sched_rr(void)
{
	if (quantum_left > 0) return 0;
	if (list_empty(&readyqueue)) { // no hay nadie mas y sigue el proceso actual
		quantum_left = get_quantum(current());
		return 0;
	}
	return 1;
}

void update_process_state_rr(struct task_struct *t, struct list_head *dst_queue)
{
	if (t->state != ST_RUN) list_del(&t->list); // un proceso en ejecución no está en ninguna cola
	if (dst_queue != NULL) {
		list_add_tail(&t->list, dst_queue);
		t->state = (dst_queue == &readyqueue) ? ST_READY : ST_BLOCKED;
	}
	else t->state = ST_RUN;
}

void sched_next_rr(void)
{
	struct task_struct *next;

	if (list_empty(&readyqueue)) next = idle_task;
	else {
		next = list_head_to_task_struct(list_first(&readyqueue));
		update_process_state_rr(next, NULL);
	}
	quantum_left = get_quantum(next);
	task_switch((union task_union *) next);
}

void schedule(void)
{
	update_sched_data_rr();
	if (needs_sched_rr()) {
		if (current() != idle_task) update_process_state_rr(current(), &readyqueue);
		sched_next_rr();
	}
}
