#include <io.h>
#include <utils.h>
#include <list.h>
#include <devices.h>
#include <sched.h>

// Queue for blocked processes in I/O 
struct list_head blocked;
struct keyboard_buffer kb_buff;
int kb_wanted = 1;   // caracteres que necesita el lector actual
struct task_struct *lector_actual = NULL;

void pasar_turno_teclado(void)
{
  if (list_empty(&blocked)) {
    lector_actual = NULL;
    return;
  }
  lector_actual = list_head_to_task_struct(list_first(&blocked));
  update_process_state_rr(lector_actual, &readyqueue);
}


//El estado es global porque una secuencia puede llegar partida en dos write.
 
#define ESC 27
#define MAX_PARAMS 2

enum { NORMAL, ESC_VISTO, PARAMS } esc_state = NORMAL;
int esc_params[MAX_PARAMS]; // los parámetros de la secuencia (fila y columna, o texto y fondo)
int esc_nparams; // en cuál de los dos parámetros estás escribiendo ahora


void run_escape(char code)
{
  int n = esc_nparams + 1;
  int a = esc_params[0], b = esc_params[1];

  switch (code) {
    case 'H': 
      if (n == 2) set_cursor(b, a); 
      break;  
    case 'P': 
      delete_char(); 
      break;
    case 'm': 
      if (n == 2) set_color(a, b);
      break;
    case 'J': 
      if (a == 2) clear_screen(); 
      break;
  }
}

void console_char(char c)
{
  switch (esc_state) {
    case NORMAL:
      if (c == ESC) esc_state = ESC_VISTO;
      else printc(c);
      break;

    case ESC_VISTO:
      if (c == '[') {
        esc_params[0] = esc_params[1] = 0;
        esc_nparams = 0;
        esc_state = PARAMS;
      }
      else esc_state = NORMAL;   // ESC suelto por lo que se ignora
      break;

    case PARAMS:
      if (c >= '0' && c <= '9') {
        if (esc_params[esc_nparams] < 1000) // evitar overflow
          esc_params[esc_nparams] = esc_params[esc_nparams] * 10 + (c - '0');
      }
      else if (c == ';') {
        if (esc_nparams < MAX_PARAMS - 1) esc_nparams++;
        else esc_state = NORMAL;   // demasiados parámetros
      }
      else {
        run_escape(c);
        esc_state = NORMAL;
      }
      break;
  }
}

int sys_write_console(char *buffer,int size)
{
  int i;

  for (i=0; i<size; i++)
    console_char(buffer[i]);

  return size;
}


int bufferIsEmpty() {
    return (kb_buff.count == 0);
}

int bufferIsFull() {
    return (kb_buff.count == BUFF_SIZE);
}

int addToBuffer(char c) {
    if (bufferIsFull()) {
        return -1;
    }
    kb_buff.buffer[kb_buff.head] = c;
    kb_buff.head = (kb_buff.head + 1) % BUFF_SIZE;
    ++kb_buff.count;

    return 0;
}

int readFromBuffer(char* b, int maxchars) {
    int i = 0;
    while (i < maxchars && !bufferIsEmpty()) {
        b[i] = kb_buff.buffer[kb_buff.tail];
        kb_buff.buffer[kb_buff.tail] = '\0'; 
        kb_buff.tail = (kb_buff.tail + 1) % BUFF_SIZE;
        --kb_buff.count;
        ++i;
    }

    return i; 
}