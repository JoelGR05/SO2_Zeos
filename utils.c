#include <utils.h>
#include <types.h>

#include <mm_address.h>
#include <mm.h>
#include <sched.h>

/* Primera página del heap de malloc en la tabla de usuario (= HEAP_FIRST de sys.c) */
#define HEAP_FIRST_PAG (2*NUM_PAG_DATA + NUM_PAG_CODE)

void copy_data(void *start, void *dest, int size)
{
  DWord *p = start, *q = dest;
  Byte *p1, *q1;
  while(size > 4) {
    *q++ = *p++;
    size -= 4;
  }
  p1=(Byte*)p;
  q1=(Byte*)q;
  while(size > 0) {
    *q1++ = *p1++;
    size --;
  }
}
/* Copia de espacio de usuario a espacio de kernel, devuelve 0 si ok y -1 si error*/
int copy_from_user(void *start, void *dest, int size)
{
  DWord *p = start, *q = dest;
  Byte *p1, *q1;
  while(size > 4) {
    *q++ = *p++;
    size -= 4;
  }
  p1=(Byte*)p;
  q1=(Byte*)q;
  while(size > 0) {
    *q1++ = *p1++;
    size --;
  }
  return 0;
}
/* Copia de espacio de kernel a espacio de usuario, devuelve 0 si ok y -1 si error*/
int copy_to_user(void *start, void *dest, int size)
{
  DWord *p = start, *q = dest;
  Byte *p1, *q1;
  while(size > 4) {
    *q++ = *p++;
    size -= 4;
  }
  p1=(Byte*)p;
  q1=(Byte*)q;
  while(size > 0) {
    *q1++ = *p1++;
    size --;
  }
  return 0;
}

/* access_ok: Checks if a user space pointer is valid
 * @type:  Type of access: %VERIFY_READ or %VERIFY_WRITE. Note that
 *         %VERIFY_WRITE is a superset of %VERIFY_READ: if it is safe
 *         to write to a block, it is always safe to read from it
 * @addr:  User space pointer to start of block to check
 * @size:  Size of block to check
 * Returns true (nonzero) if the memory block may be valid,
 *         false (zero) if it is definitely invalid
 */
int access_ok(int type, const void * addr, unsigned long size)
{
  unsigned long addr_ini, addr_fin, pag;

  addr_ini=(((unsigned long)addr)>>12);
  addr_fin=((((unsigned long)addr)+(size ? size - 1 : 0))>>12);
  if (addr_fin < addr_ini) return 0; //This looks like an overflow ... deny access

  switch(type)
  {
    case VERIFY_WRITE:
      /* Should suppose no support for automodifyable code */
      if ((addr_ini>=PAG_LOG_INIT_DATA)&&
          (addr_fin<PAG_LOG_INIT_DATA+NUM_PAG_DATA))
	  return 1;
      break;   /* no caer al default: el código no se puede escribir */
    default:
      if ((addr_ini>=PAG_LOG_INIT_DATA)&&
          (addr_fin<(PAG_LOG_INIT_DATA+NUM_PAG_CODE+NUM_PAG_DATA)))
          return 1;
  }

  /* válido si todas las páginas del bloque están en la zona
     del heap y mapeadas en la tabla de usuario del proceso actual */
  if (size == 0) return 0;
  addr_fin = (((unsigned long)addr) + size - 1) >> 12;   // última página tocada
  if (addr_ini < PAG_LOG_INIT_DATA + HEAP_FIRST_PAG ||
      addr_fin >= PAG_LOG_INIT_DATA + TOTAL_PAGES) return 0;

  page_table_entry *UTP = (page_table_entry *)(get_frame(get_DIR(current()), 1) << 12);
  for (pag = addr_ini; pag <= addr_fin; pag++)
    if (!UTP[pag - PAG_LOG_INIT_DATA].bits.present) return 0;
  return 1;
}
