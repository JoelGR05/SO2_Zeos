/*
 * io.h - Definició de l'entrada/sortida per pantalla en mode sistema
 */

#ifndef __IO_H__
#define __IO_H__

#include <types.h>

typedef enum {
    NEGRO       = 0x00, 
    AZUL        = 0x01, 
    VERDE       = 0x02, 
    CYAN        = 0x03, 
    ROJO        = 0x04, 
    MAGENTA     = 0x05, 
    MARRON      = 0x06,
    GRIS_CLARO  = 0x07 
} Color;

extern int zeos_ticks;


/** Screen functions **/
/**********************/

void printc(char c);
void printc_xy(Byte x, Byte y, char c);
void printk(char *string);
void printk_color(char *string, Color color);
void printc_color(char c, Color color);
void print_hex(long val);

void set_cursor(int x, int y);
void set_color(int fg, int bg);
void delete_char(void);
void clear_screen(void);

#endif  /* __IO_H__ */
