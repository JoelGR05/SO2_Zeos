/*
 * sys.c - Syscalls implementation
 */
#include <devices.h>

#include <utils.h>

#include <io.h>

#include <mm.h>

#include <mm_address.h>

#include <sched.h>

#include <errno.h>

#define LECTURA 0
#define ESCRIPTURA 1

#define TEMP_FIRST (NUM_PAG_DATA + NUM_PAG_CODE) // Primera entrada libre de la tabla de usuario
#define FORK_NUM_PAG (NUM_PAG_DATA + 3)          // datos+pila, PCB, directorio y tabla de usuario

#define HEAP_FIRST (TEMP_FIRST + NUM_PAG_DATA)   // 48


void ret_from_fork(void);

static int next_pid = 2; // 0 es idle y 1 es init

int zeos_ticks;


int check_fd(int fd, int permissions)
{
  if (fd!=1) return -EBADF;
  if (permissions!=ESCRIPTURA) return -EACCES;
  return 0;
}

int sys_ni_syscall()
{
	return -ENOSYS;
}

int sys_write(int fd, char *buffer, int size)
{
  int err = check_fd(fd, ESCRIPTURA); // validar descriptor de fichero  
  if (err < 0) return err;

   // validar tamaño
  
  if (size < 0) return -EINVAL; 
  if (size == 0) return 0;

  if(buffer == NULL) return -EFAULT;
  // Validar permisos de lectura en la memoria de usuario
  if (!access_ok(VERIFY_READ, buffer, size)) return -EFAULT; 

 
  // copiar de usuario al kernel
  char local_buffer[256]; // he usado 256 pero podria ser otro tamaño
  int bytes_left = size;
  int bytes_written = 0;

  while (bytes_left > 0) {
    int segment_buff_length = (bytes_left > 256) ? 256 : bytes_left;

    copy_from_user(buffer + bytes_written, local_buffer, segment_buff_length); // copia del usuario al kernel

    int ret = sys_write_console(local_buffer, segment_buff_length); // imprime en pantalla con printc
    if (ret < 0) return ret;

    bytes_written += ret;
    bytes_left -= ret;
  }

  return bytes_written;
}

int sys_gettime(void)
{
  return zeos_ticks;
}

int sys_getpid(void)
{
  return current()->PID;
}


/*
 * sys_fork - crea un proceso hijo como copia del proceso actual
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   al padre, el PID del hijo o -ENOMEM si no hay marcos libres;
 *   al hijo, 0 (lo pone ret_from_fork, no esta función)
 *
 * Notas: se comparten la tabla de sistema y las páginas de código, que son de
 * solo lectura. El hijo tiene directorio, tabla de usuario, PCB y datos+pila
 * propios. Sus marcos no están en la tabla del padre, así que para copiarlos
 * se mapean un momento en entradas libres de esta y después se borran esas
 * entradas y se hace flush del TLB.
 * La pila de sistema copiada tiene 17 palabras: 5 del contexto de usuario, 11
 * de SAVE_ALL y el retorno al handler (K-17). Debajo se añaden ret_from_fork
 * (K-18) y un EBP falso (K-19) al que apunta kernel_esp. Al entrar por primera
 * vez, task_switch hace popl %ebp y ret a ret_from_fork. Si cambia SAVE_ALL
 * o el handler, estas posiciones también cambian.
 * El hijo empieza a ejecutarse cuando el planificador lo elige.
 */
int sys_fork(void)
{
  struct task_struct *padre = current();
  page_table_entry *dir_padre = get_DIR(padre);
  page_table_entry *SPT = get_PT(padre);
  page_table_entry *UTP_padre = (page_table_entry *) (get_frame(dir_padre, 1) << 12);
  int frames[FORK_NUM_PAG];
  int i;

  // Se piden todos los marcos al principio
  for (i = 0; i < FORK_NUM_PAG; i++) {
    frames[i] = alloc_frame();
    if (frames[i] < 0) {
      while (--i >= 0) free_frame(frames[i]);
      return -ENOMEM;
    }
  }
  int p_frame = frames[NUM_PAG_DATA];
  int Dir = frames[NUM_PAG_DATA + 1];
  int UMarco = frames[NUM_PAG_DATA + 2];

  set_ss_pag(SPT, p_frame, p_frame, 0);
  set_ss_pag(SPT, Dir, Dir, 0);
  set_ss_pag(SPT, UMarco, UMarco, 0);

  union task_union *hijo = (union task_union *) (p_frame << 12);
  copy_data(padre, hijo, sizeof(union task_union));

  // Directorio y tabla de usuario propios la tabla de sistema se comparte
  page_table_entry *dir_hijo = (page_table_entry *) (Dir << 12);
  page_table_entry *UTP_hijo = (page_table_entry *) (UMarco << 12);
  clear_page_table(dir_hijo);
  clear_page_table(UTP_hijo);
  set_ss_pag(dir_hijo, KERNEL_START >> 22, get_frame(dir_padre, 0), 0);
  set_ss_pag(dir_hijo, L_USER_START >> 22, UMarco, 1);
  hijo->task.dir_pages_baseAddr = dir_hijo;

  for (i = 0; i < NUM_PAG_CODE; i++) UTP_hijo[NUM_PAG_DATA + i].entry = UTP_padre[NUM_PAG_DATA + i].entry;

  for (i = 0; i < NUM_PAG_DATA; i++) set_ss_pag(UTP_hijo, i, frames[i], 1);

  for (i = 0; i < NUM_PAG_DATA; i++) {
    set_ss_pag(UTP_padre, TEMP_FIRST + i, frames[i], 0);
    copy_data((void *) (L_USER_START + i * PAGE_SIZE),
              (void *) (L_USER_START + (TEMP_FIRST + i) * PAGE_SIZE), PAGE_SIZE);
    del_ss_pag(UTP_padre, TEMP_FIRST + i);
  }
  set_cr3(dir_padre); // flush del TLB

  // Heap: el hijo hereda una copia de toda página presente del padre
  // a partir de HEAP_FIRST (la cabecera de cada región va dentro)
  int p;
  for (p = HEAP_FIRST; p < TOTAL_PAGES; p++) {
    if (UTP_padre[p].bits.present == 0) continue;

    int frame = alloc_frame();
    if (frame < 0) {
      // deshacer marcos del heap ya puestos en el hijo
      for (i = HEAP_FIRST; i < p; i++)
        if (UTP_hijo[i].bits.present) free_frame(get_frame(UTP_hijo, i));
      // liberar los que se reservaron al principio del fork
      for (i = 0; i < FORK_NUM_PAG; i++) free_frame(frames[i]);
      return -ENOMEM;
    }

    set_ss_pag(UTP_hijo, p, frame, 1);               // el hijo la ve en p
    set_ss_pag(UTP_padre, TEMP_FIRST, frame, 0);     // el padre, en TEMP
    copy_data((void *) (L_USER_START + p * PAGE_SIZE),
              (void *) (L_USER_START + TEMP_FIRST * PAGE_SIZE), PAGE_SIZE);
    del_ss_pag(UTP_padre, TEMP_FIRST);
    set_cr3(dir_padre);                              // flush: se reutiliza TEMP_FIRST
  }

  hijo->task.PID = next_pid++;

  hijo->stack[KERNEL_STACK_SIZE - 18] = (unsigned long) ret_from_fork;
  hijo->stack[KERNEL_STACK_SIZE - 19] = 0;
  hijo->task.kernel_esp = (unsigned long) &hijo->stack[KERNEL_STACK_SIZE - 19];

  hijo->task.state = ST_READY;
  list_add_tail(&hijo->task.list, &readyqueue);
  return hijo->task.PID;
}


/*
 * sys_exit - destruye el proceso actual y cede la CPU a otro
 *
 * Parámetros:
 *   ninguno
 * Retorno:
 *   no vuelve nunca
 *
 * Notas: libera datos+pila, tabla de usuario, directorio y PCB. No libera las
 * páginas de código ni la tabla de sistema porque otros procesos las comparten.
 * Se sigue usando la pila del PCB ya liberado hasta acabar el cambio de
 * contexto. free_frame solo marca el marco como libre sin borrarlo,
 * y las interrupciones están desactivadas durante la llamada así que nadie
 * puede reutilizarlo antes. Si fork reutiliza el marco, escribe el mismo mapeo.
 * Se llama a sched_next_rr y no a schedule, que devolvería este proceso a la
 * readyqueue. Como un proceso en ejecución no está en ninguna cola no hay que
 * sacarlo de ninguna.
 */
void sys_exit(void)
{
  struct task_struct *t = current();
  page_table_entry *dir = get_DIR(t);
  int UMarco = get_frame(dir, 1);
  page_table_entry *UTP = (page_table_entry *) (UMarco << 12);
  int i;

  for (i = 0; i < NUM_PAG_DATA; i++)
    free_frame(get_frame(UTP, i));

  // Heap: liberar toda página presente a partir de HEAP_FIRST
  for (i = HEAP_FIRST; i < TOTAL_PAGES; i++)
    if (UTP[i].bits.present) free_frame(get_frame(UTP, i));

  free_frame(UMarco);
  free_frame(((unsigned int) dir) >> 12);
  free_frame(((unsigned int) t) >> 12);

  sched_next_rr(); // no vuelve
}



int sys_read(char *b, int maxchars) {

  if(maxchars < 0 || b == NULL) return -EINVAL;
  if(maxchars == 0) return 0;

  if(!access_ok(VERIFY_WRITE, b, maxchars)) return -EFAULT;

  char buff[BUFF_SIZE];
  int total_read = 0;

  if(!list_empty(&blocked)) {
    update_process_state_rr(current(), &blocked);
    sched_next_rr();
  }

  while(total_read < maxchars) {
    
    int to_read = maxchars - total_read;
    to_read = (to_read > BUFF_SIZE)? BUFF_SIZE : to_read;

    int bytes_read = readFromBuffer(buff, to_read);

    if(copy_to_user(buff, b + total_read, bytes_read)<0) return -EFAULT;
    total_read += bytes_read;


    if(total_read < maxchars) {
      int rem = maxchars - total_read;
      kb_wanted = (rem > BUFF_SIZE) ? BUFF_SIZE : rem;
      current()->state = ST_BLOCKED;
      list_add(&current()->list, &blocked);
      sched_next_rr();
    }

    
  }

  if(!list_empty(&blocked)) {
      struct task_struct *t = list_entry(list_first(&blocked), struct task_struct, list);
      update_process_state_rr(t, &readyqueue);
  }
  return total_read;

}



/*
 * malloc/free: cada región ocupa páginas completas a partir de HEAP_FIRST.
 * Al principio de la región se guarda una cabecera (int) con los bytes
 * pedidos, y malloc devuelve la dirección justo después de la cabecera.
 *
 *   inicio de página                         
 *   [ num_bytes | datos del usuario ...      | sobra ]
 *                ^ dirección devuelta
 */
#define HEAP_PAGES(bytes) (((bytes) + sizeof(int) + PAGE_SIZE - 1) / PAGE_SIZE)

int sys_malloc(int num_bytes) {
  if (num_bytes <= 0) return -EINVAL;
  int npages = HEAP_PAGES(num_bytes);              // incluye la cabecera

  page_table_entry *UTP = (page_table_entry *) (get_frame(get_DIR(current()), 1) << 12);

  // npages páginas lógicas consecutivas libres
  int i = HEAP_FIRST, consecutive = 0;
  while (consecutive < npages && i < TOTAL_PAGES) {
    if (UTP[i].bits.present == 0) consecutive++;
    else consecutive = 0;
    i++;
  }
  if (consecutive < npages) return -ENOMEM;
  int first_page = i - npages;

  // un marco por página; si falla, se deshace
  for (int j = 0; j < npages; j++) {
    int frame = alloc_frame();
    if (frame < 0) {
      while (--j >= 0) {
        free_frame(get_frame(UTP, first_page + j));
        del_ss_pag(UTP, first_page + j);
      }
      return -ENOMEM;
    }
    set_ss_pag(UTP, first_page + j, frame, 1);
  }

  // cabecera al principio de la región (página del propio proceso, ya mapeada)
  int *cab = (int *) (L_USER_START + first_page * PAGE_SIZE);
  *cab = num_bytes;
  return (int) (cab + 1);                          // justo después de la cabecera
}

int sys_free(char *region) {
  if (region == NULL) return -EINVAL;

  int *cab = (int *) region - 1;                   // la cabecera está justo antes
  unsigned int dir = (unsigned int) cab;
  if (dir & (PAGE_SIZE - 1)) return -EINVAL;       // no es el inicio de una región
  if (dir < L_USER_START) return -EINVAL;
  int first_page = (dir - L_USER_START) / PAGE_SIZE;
  if (first_page < HEAP_FIRST || first_page >= TOTAL_PAGES) return -EINVAL;

  page_table_entry *UTP = (page_table_entry *) (get_frame(get_DIR(current()), 1) << 12);
  if (UTP[first_page].bits.present == 0) return -EINVAL;   // no reservada (o doble free)

  int npages = HEAP_PAGES(*cab);
  if (*cab <= 0 || first_page + npages > TOTAL_PAGES) return -EINVAL;  // cabecera corrupta

  for (int j = 0; j < npages; j++) {
    if (UTP[first_page + j].bits.present == 0) break;
    free_frame(get_frame(UTP, first_page + j));
    del_ss_pag(UTP, first_page + j);
  }

  set_cr3(get_DIR(current()));                     // flush del TLB
  return 0;
}
