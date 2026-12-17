/*
 * libc.c 
 */

#include <libc.h>

#include <types.h>

#include <errno.h>

int errno;

void itoa(int a, char *b)
{
  int i, i1;
  char c;
  
  if (a==0) { b[0]='0'; b[1]=0; return ;}
  
  i=0;
  while (a>0)
  {
    b[i]=(a%10)+'0';
    a=a/10;
    i++;
  }
  
  for (i1=0; i1<i/2; i1++)
  {
    c=b[i1];
    b[i1]=b[i-i1-1];
    b[i-i1-1]=c;
  }
  b[i]=0;
}

int strlen(char *a)
{
  int i;
  
  i=0;
  
  while (a[i]!=0) i++;
  
  return i;
}

/*
 * perror - escribe por pantalla un mensaje con el error de la última
 *          llamada a sistema que ha fallado
 *
 * Parámetros:
 *   msg: texto que se escribe antes del error, si es NULL solo se escribe el error
 * Retorno:
 *   nada
 *
 * Notas: el código de error lo deja el wrapper en errno cuando el kernel
 * devuelve un valor negativo. Solo traduce los códigos que puede devolver
 * nuestro kernel; para cualquier otro escribe su número.
 */
void perror(char *msg) {
  if (msg != NULL) {
    write(1, (char *)msg, strlen((char *)msg));
    write(1, ": ", 2);
  }
 // hay mas pero estos son los comunes
  switch(errno) {
  case EBADF: 
    write(1, "Bad file descriptor\n", 20);
    break;
  case EFAULT:  
    write(1, "Bad address\n", 12);
    break;
  case EACCES:  
    write(1, "Permission denied\n", 18);
    break;
  case EINVAL:  
    write(1, "Invalid argument\n", 17);
    break;
  case ENOSYS:  
    write(1, "Function not implemented\n", 25);
    break;
  case ENOMEM:
    write(1, "Out of memory\n", 14);
    break;
  case EPERM:
    write(1, "Operation not permitted\n", 24);
    break;
  case ENOSPC:
    write(1, "No space left on device\n", 24);
    break;
  case EIDRM:
    write(1, "Identifier removed\n", 19);
    break;
  default:
    write(1, "Unknown error ", 14);
    char num[12];
    itoa(errno, num);
    write(1, num, strlen(num));
    write(1, "\n", 1);
    break;
  }
}

