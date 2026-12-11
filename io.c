/*
 * io.c - 
 */

#include <io.h>

#include <types.h>

#include <hardware.h>

/**************/
/** Screen  ***/
/**************/

#define NUM_COLUMNS 80
#define NUM_ROWS    25

Byte x, y=19; //cursor
Byte attr = 0x02;   // color actual: fondo (bits 4-6) y texto (bits 0-3)


void printc(char c)
{
  bochs_out(c);
  if (c=='\n')
  {
    x = 0;
    y=(y+1)%NUM_ROWS;
  }
  else
  {
    Word ch = (Word) (c & 0x00FF) | (attr << 8);
	Word *screen = (Word *)0xb8000;
	screen[(y * NUM_COLUMNS + x)] = ch;
    if (++x >= NUM_COLUMNS)
    {
      x = 0;
      y=(y+1)%NUM_ROWS;
    }
  }
}

void printc_xy(Byte mx, Byte my, char c)
{
  Byte cx, cy;
  cx=x;
  cy=y;
  x=mx;
  y=my;
  printc(c);
  x=cx;
  y=cy;
}

void printk(char *string)
{
  int i;
  for (i = 0; string[i]; i++)
    printc(string[i]);
}

void printk_color(char *string, Color color){
  int i;
  for (i = 0; string[i]; i++){
    printc_color(string[i], color);
  }
}

void printc_color(char c, Color color) {
  bochs_out(c);
  if (c=='\n')
  {
    x = 0;
    y=(y+1)%NUM_ROWS;
  }
  else
  {
    Word atributoC = (Word)(color & 0xFF);
    Word ch = (Word) (c & 0x00FF) | (atributoC<<8);
    Word *screen = (Word *)0xb8000;
    screen[(y * NUM_COLUMNS + x)] = ch;
    if (++x >= NUM_COLUMNS)
    {
      x = 0;
      y=(y+1)%NUM_ROWS;
    }
  }
}

void print_hex(long val)
{
  char hex_digits[] = "0123456789ABCDEF";
  int i;
  for (i = 28; i >= 0; i -= 4) {
    printc(hex_digits[(val >> i) & 0xF]); //Aisla los 4 bits indicados por i, convierte ese valor en su 
                                          //dígito hexadecimal equivalente mediante la tabla e imprime el caracter en pantalla.
  }
}

void set_cursor(int cx, int cy)
{
  if (cx >= 0 && cx < NUM_COLUMNS && cy >= 0 && cy < NUM_ROWS) {
    x = cx;
    y = cy;
  }
}

void set_color(int col_texto, int fondo)
{
  if (col_texto >= 0 && col_texto < 16 && fondo >= 0 && fondo < 8) {
    attr = (fondo << 4) | col_texto;
  }
}

void delete_char(void)
{
  Word *screen = (Word *)0xb8000;
  screen[y * NUM_COLUMNS + x] = ' ' | (attr << 8);
}

void clear_screen(void)
{
  Word *screen = (Word *)0xb8000;
  int i;
  for (i = 0; i < NUM_COLUMNS * NUM_ROWS; i++)
    screen[i] = ' ' | (attr << 8);
  x = 0;
  y = 0;
}
