#include "trap.h"

    .text
    .global _start
_start:
    lu12i.w     $a0, -0x7fff0
    addi.w      $t0, $zero, 42
    st.w        $t0, $a0, 0
    ld.w        $t1, $a0, 0
    beq         $t1, $t0, write_byte
    addi.w      $t1, $zero, -1
write_byte:
    addi.w      $t2, $zero, 0x5a
    st.b        $t2, $a0, 5
    ld.b        $t3, $a0, 5
    HIT_GOOD_TRAP

    .data
    .word 0x11223344, 0x55667788
