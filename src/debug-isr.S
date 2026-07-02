/*
 * SPDX-License-Identifier: MIT
 */

    .global isr_handler
    .global debug_resume 

debug_a:
    .byte 0

debug_x:
    .byte 0

debug_y:
    .byte 0

debug_p:
    .byte 0

debug_sp:
    .byte 0

debug_pc:
    .word 0

debug_reset:
    .word 0

isr_handler:
    sta debug_a

    ; Save PSR and check if breakpoint flag is set
    pla
    sta debug_p
    and #$10
    beq not_breakpoint
    
    ; Save X
    txa
    sta debug_x

    ; Save Y
    tya
    sta debug_y

    ; Save PC
    pla
    sta debug_pc
    pla
    sta debug_pc + 1

    ; Save stack pointer
    tsx
    txa
    sta debug_sp

    ; Save reset vector
    lda $fffc
    sta debug_reset
    lda $fffd
    sta debug_reset + 1

    lda #<debug_resume
    sta $fffc
    lda #>debug_resume
    sta $fffd

    ; Invoke exit(0)
    lda #0
    sta $ffec
    sta $ffec

    lda #$ff
    sta $ffef

    ; Execution jumps to the monitor at this point. The monitor can resume with
    ; a reset

debug_resume:
    ; Restore saved reset vector
    lda debug_reset
    sta $fffc
    lda debug_reset + 1
    sta $fffd

    ; Restore stack pointer
    lda debug_sp
    tax
    txs

    ; Restore PC
    lda debug_pc + 1
    pha

    lda debug_pc
    pha

    ; Restore PSR by pushing it back on the stack
    lda debug_p
    pha

    lda debug_y
    tay

    lda debug_x
    tax

    lda debug_a
    rti

not_breakpoint:
    lda debug_p
    pha

    lda debug_a
    rti ; Or jump to your normal ISR
