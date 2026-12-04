#include <asm.h>
#include <segment.h>
#include <errno.h>

/*
 * task_switch - cambia la ejecución del proceso actual al proceso 'new'
 *
 * Parámetros:
 *   new: task_union del proceso que pasa a ejecutarse
 *     
 * Retorno:
 *   nada
 *
 * Notas: guarda en la pila del proceso actual los registros
 * que el compilador no puede preservar al cambiar de
 * pila. Al volver del call se puede estar ya en otro proceso: este proceso
 * solo sale de ese call cuando alguien vuelva a cambiar a él.
 */
ENTRY(task_switch)
    pushl %ebp          //enlace dinamico
    movl %esp, %ebp

    pushl %esi          // ESI, EDI y EBX los debe preservar quien es llamado
    pushl %edi          // al cambiar de pila el compilador no puede garantizarlo, así que cada proceso
    pushl %ebx          // los deja en su propia pila y los recupera cuando vuelve a ejecutarse

    pushl 8(%ebp)       // paso 'new' como parámetro a inner_task_switch

    call inner_task_switch

    addl $4, %esp       // quito el parámetro 'new' que puse antes del call
    popl %ebx           // restauro en orden inverso al push los registros que guardó este proceso
    popl %edi
    popl %esi

    movl %ebp, %esp     // deshago el enlace dinámico
    popl %ebp

    ret

/*
 * aux_inner_task_switch - guarda el punto de reanudación del proceso actual
 *                         y pasa a la pila de sistema del nuevo
 *
 * Parámetros:
 *   esp_to_save: dirección del campo kernel_esp del proceso actual
 *   esp_new: kernel_esp del nuevo proceso 
 * Retorno:
 *   nada 
 *
 */
ENTRY(aux_inner_task_switch)
    movl 4(%esp), %eax      // eax = &current()->kernel_esp 
    movl %ebp, (%eax)       // guardo el ebp de innner_task_switch -> es el punto donde reanudara este proceso
    
    movl 8(%esp), %esp      //cambio a la pila de sistema del nuevo proceso (segundo parámetro)

    popl %ebp               //recupero el ebp que guardó el nuevo

    ret                     // salta a la dirección de retorno guardada en la pila del nuevo
