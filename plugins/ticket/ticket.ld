/* The SDK's app.ld with two parts of the code set apart, so that Ticket needs less memory:
   .draw  the drawing code. While the reading data is gathered its place holds the listings; ticket.c
          then reads it back from app.bin.
   .load  the gathering code, last in the image. Afterwards its place, and LATE bytes in all, hold the
          fonts, the cover and the canvases. */
MEMORY { ram (rwx) : ORIGIN = 0, LENGTH = DEFINED(APP_MEM) ? APP_MEM : 64K }
ENTRY(_start)
SECTIONS {
  .text   : { KEEP(*(.header)) *(.text._start) *(.text .text.*) } > ram
  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > ram
  .data   : { *(.data .data.* .sdata .sdata.*) } > ram
  .draw   : { . = ALIGN(4); __draw_start = .; *(.draw) . = ALIGN(4); __draw_end = .; } > ram
  .load   : { . = ALIGN(4); __late_start = .; *(.load) . = ALIGN(4); __load_end = .; } > ram
  .late (NOLOAD) : { . += LATE - (__load_end - __late_start); __late_end = .; } > ram
  .bss    : { *(.bss .bss.* .sbss .sbss.* COMMON) } > ram
  __mem_size = ALIGN(. + APP_STACK, 16);
  ASSERT(__load_end - __late_start + 5520 <= LATE, "LATE is too small for what loading keeps (Loading in ticket.c)")
  ASSERT(__mem_size <= LENGTH(ram), "Ticket needs more than APP_MEM")
  /DISCARD/ : { *(.eh_frame) *(.comment) *(.riscv.attributes) *(.note.*) }
}
