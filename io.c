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

Byte x, y=19;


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
    Word ch = (Word) (c & 0x00FF) | 0x0200;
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