#include <io.h>
#include <utils.h>
#include <list.h>
#include <devices.h>

// Queue for blocked processes in I/O 
struct list_head blocked;
struct keyboard_buffer kb_buff;
int kb_wanted = 1;   // caracteres que necesita el lector actual


int sys_write_console(char *buffer,int size)
{
  int i;
  
  for (i=0; i<size; i++)
    printc(buffer[i]);
  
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