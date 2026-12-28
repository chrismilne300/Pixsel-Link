/* Linux user-mode emulator harness only, Motorola 68000 instructions. */
    .text
    .globl _start
_start:
    jsr main
    move.l %d0,%d1
    moveq #1,%d0
    trap #0
    illegal
    .globl plm_sys_write
plm_sys_write:
    movem.l %d2-%d3,-(%sp)
    move.l 12(%sp),%d1
    move.l 16(%sp),%d2
    move.l 20(%sp),%d3
    moveq #4,%d0
    trap #0
    movem.l (%sp)+,%d2-%d3
    rts
    .globl plm_sys_exit
plm_sys_exit:
    move.l 4(%sp),%d1
    moveq #1,%d0
    trap #0
    illegal
    .section .note.GNU-stack,"",@progbits
