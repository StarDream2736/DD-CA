.macro put reg
.Ltx\@:
    ld.w $r29,$r4,1020
    andi $r29,$r29,1
    beq $r29,$r0,.Ltx\@
    st.b \reg,$r4,1016
.endm

.macro print bytes:vararg
    .irp ch,\bytes
        addi.w $r28,$r0,\ch
        put $r28
    .endr
.endm

.macro state value
    addi.w $r27,$r0,\value
    st.w $r27,$r4,1024
.endm

.macro hexbyte reg
    addi.w $r25,$r0,4
.Ldigit\@:
    srl.w $r26,\reg,$r25
    andi $r26,$r26,15
    slti $r24,$r26,10
    bne $r24,$r0,.Lnumber\@
    addi.w $r26,$r26,7
.Lnumber\@:
    addi.w $r26,$r26,48
    put $r26
    addi.w $r25,$r25,-4
    bge $r25,$r0,.Ldigit\@
.endm

.text
.global _start
_start:
    lu12i.w $r4,-262912
    lu12i.w $r5,-524272
    state 1
    print 83,79,82,84,62
command:
    ld.w $r6,$r4,1020
    andi $r6,$r6,2
    beq $r6,$r0,command
    ld.b $r7,$r4,1016
    addi.w $r6,$r0,13
    beq $r7,$r6,command
    addi.w $r6,$r0,10
    beq $r7,$r6,command
    addi.w $r6,$r0,83
    beq $r7,$r6,start
    addi.w $r6,$r0,70
    beq $r7,$r6,start
    addi.w $r6,$r0,67
    beq $r7,$r6,start
    state 16
    print 63,13,10
    beq $r0,$r0,command
start:
    state 2
    addi.w $r8,$r0,1
    addi.w $r9,$r5,0
    addi.w $r10,$r0,0
group:
    addi.w $r11,$r0,0
    addi.w $r12,$r0,0
    addi.w $r13,$r0,0
    addi.w $r14,$r0,37
generate:
    add.w $r15,$r9,$r11
    ld.w $r16,$r15,0
    addi.w $r17,$r0,4
    bne $r8,$r17,store
    addi.w $r17,$r0,5
    sll.w $r16,$r14,$r17
    add.w $r14,$r16,$r14
    addi.w $r14,$r14,17
    addi.w $r16,$r14,0
store:
    st.w $r16,$r15,256
    add.w $r12,$r12,$r16
    xor $r13,$r13,$r16
    addi.w $r11,$r11,4
    addi.w $r17,$r0,64
    blt $r11,$r17,generate
    addi.w $r18,$r9,256
    addi.w $r19,$r18,60
outer:
    addi.w $r20,$r18,0
    addi.w $r21,$r0,0
inner:
    ld.w $r15,$r20,0
    ld.w $r16,$r20,4
    bge $r16,$r15,next
    st.w $r16,$r20,0
    st.w $r15,$r20,4
    addi.w $r21,$r20,0
    addi.w $r10,$r10,1
next:
    addi.w $r20,$r20,4
    bltu $r20,$r19,inner
    addi.w $r19,$r21,0
    bltu $r18,$r19,outer
    addi.w $r6,$r0,70
    bne $r7,$r6,checksum_fault
    ld.w $r15,$r18,0
    ld.w $r16,$r18,4
    st.w $r16,$r18,0
    st.w $r15,$r18,4
checksum_fault:
    addi.w $r6,$r0,67
    bne $r7,$r6,verify
    ld.w $r15,$r18,60
    addi.w $r15,$r15,1
    st.w $r15,$r18,60
verify:
    addi.w $r22,$r0,0
    addi.w $r11,$r0,0
    lu12i.w $r17,-524288
check:
    ld.w $r16,$r18,0
    blt $r16,$r17,order_error
    add.w $r22,$r22,$r16
    xor $r13,$r13,$r16
    addi.w $r17,$r16,0
    addi.w $r18,$r18,4
    addi.w $r11,$r11,1
    addi.w $r6,$r0,16
    blt $r11,$r6,check
    bne $r12,$r22,sum_error
    bne $r13,$r0,sum_error
    addi.w $r9,$r9,64
    addi.w $r8,$r8,1
    addi.w $r6,$r0,5
    blt $r8,$r6,group
    state 4
    print 80,65,83,83,32,52,47,52,32,83,87,61
    addi.w $r6,$r0,8
    srl.w $r23,$r10,$r6
    hexbyte $r23
    hexbyte $r10
    beq $r0,$r0,finish
order_error:
    state 8
    print 79,82,68,32
    hexbyte $r8
    print 58
    hexbyte $r11
    beq $r0,$r0,finish
sum_error:
    state 8
    print 83,85,77,32
    hexbyte $r8
finish:
    print 13,10
    beq $r0,$r0,command

.data
.word 9,-7,4,0,1,8,-2,6,3,5,2,-3,7,-4,-5,-6
.word 15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0
.word 0x80000000,0x7fffffff,0,-1,1,0,-1,1,42,42,-42,-42,0x80000000,0x7fffffff,0,0
.space 320
