    .syntax unified
    .section .text.dark_start, "ax", %progbits
    .arm
    .global dark_start
    .type dark_start, %function
dark_start:
    ldr r0, =0x8010
    ldr r1, =0x0400006C
    strh r0, [r1]
    add r1, r1, #0x1000
    strh r0, [r1]
    ldr pc, =_start
    .pool
