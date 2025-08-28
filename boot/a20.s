.set PS2_DATA_PORT, 0x60
.set PS2_STATUS_REGISTER, 0x64
.set PS2_COMMAND_REGISTER, 0x64

.set PS2_OUTPUT_BUFFER_STATUS_FLAG, 0x01
.set PS2_INPUT_BUFFER_STATUS_FLAG, 0x02

.set PS2_DISABLE_FIRST_PORT, 0xAD
.set PS2_ENABLE_FIRST_PORT, 0xAE

.set PS2_READ_CTRL_OUTPUT_PORT, 0xD0
.set PS2_WRITE_CTRL_OUTPUT_PORT, 0xD1

.set PS2_ENABLE_A20, 0x02

.macro ps2_command command
	movb \command, %al
	outb %al, $PS2_COMMAND_REGISTER
.endm

.section .text
.code16
  # check if A20 gate is enabled
.global enable_a20
enable_a20:
  mov $a20_check_msg, %si
  call print
  call checkA20
  je enabled

  # A20 is disabled, we need to enable it
  mov $disabled_msg, %si
  call print

  mov $a20_enable_msg, %si
  call print

  # A20 BIOS method
a20_bios:
  mov $a20_enable_bios_msg, %si
  call print

  movw $0x2401, %ax
  int $0x15

  mov $0x0001, %cx
  call delay

  call checkA20
  je enabled

  mov $fail_msg, %si
  call print

  # A20 keyboard controller method
a20_keyboard:
  mov $a20_enable_kb_msg, %si
  call print

  cli
  call ps2_wait_outbuf
  ps2_command $PS2_DISABLE_FIRST_PORT

  call ps2_wait_outbuf
  ps2_command $PS2_READ_CTRL_OUTPUT_PORT

  call ps2_wait_inbuf
  inb $PS2_DATA_PORT, %al

  call ps2_wait_outbuf
  ps2_command $PS2_WRITE_CTRL_OUTPUT_PORT

  movb %bl, %al
  orb $PS2_ENABLE_A20, %al
  outb %al, $PS2_DATA_PORT

  call ps2_wait_outbuf
  ps2_command $PS2_ENABLE_FIRST_PORT
  sti

  mov $0x0001, %cx
  call delay

  call checkA20
  je enabled

  mov $fail_msg, %si
  call print

  # A20 I/O 0xEE method
a20_io_ee:
  mov $a20_enable_io_ee_msg, %si
  call print

  inb $0xee, %al

  mov $0x0001, %cx
  call delay

  call checkA20
  je enabled

  mov $fail_msg, %si
  call print

  # fast A20 method
a20_fasta20:
  mov $a20_enable_fasta20_msg, %si
  call print

  inb $0x92, %al
  orb $0x02, %al
  andb $0xFE, %al
  outb %al, $0x92

  mov $0x1000, %cx
  call delay

  call checkA20
  je enabled

  mov $fail_msg, %si
  call print

  mov $a20_fail, %si
  call print

  jmp error


enabled:
  mov $enabled_msg, %si
  call print

  ret


  # ############################################
  # checkA20
  #   checks if A20 line is enabled
  #   equal flag: * clear, if A20 is enabled
  #               * set, if A20 is disabled
  # ############################################
checkA20:
  push %ds
  push %es
  push %si
  push %di

  mov $0x0000, %ax
  mov %ax, %ds
  mov $0xFFFF, %ax
  mov %ax, %es

  mov $0x0500, %si
  mov $0x0510, %di

  movw %ds:(%si), %cx
  movw %es:(%di), %dx
  cmp %cx, %dx

  pop %di
  pop %si
  pop %es
  pop %ds
  ret


  # delays for at least a given number of cycles.
  # CX: number of cycles to delay
delay:
  nop
  loop delay
  ret


ps2_wait_inbuf:
	inb $PS2_STATUS_REGISTER, %al
	test $PS2_INPUT_BUFFER_STATUS_FLAG, %al
	jnz ps2_wait_outbuf
	ret


ps2_wait_outbuf:
	inb $PS2_STATUS_REGISTER, %al
	test $PS2_OUTPUT_BUFFER_STATUS_FLAG, %al
	jnz ps2_wait_outbuf
	ret


.section .data
a20_check_msg:
  .ascii "Checking A20..."
  .byte 0

a20_enable_msg:
  .ascii "Enabling A20..."
  .byte 13
  .byte 10
  .byte 0

a20_fail:
  .ascii "Could not enable A20 gate. HALT"
  .byte 13
  .byte 10
  .byte 0

a20_enable_bios_msg:
  .ascii " BIOS: "
  .byte 0

a20_enable_kb_msg:
  .ascii " keyboard controller: "
  .byte 0

a20_enable_io_ee_msg:
  .ascii " io 0xEE method: "
  .byte 0

a20_enable_fasta20_msg:
  .ascii " fast A20 method: "
  .byte 0
