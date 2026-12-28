/* The SDK's app.ld with the drawing code and its pictures set apart, last in the image. While the reading
   data is loaded their place, WORK bytes in all, holds the files read and written; insights.c then
   reads them back from app.bin. */
MEMORY { ram (rwx) : ORIGIN = 0, LENGTH = DEFINED(APP_MEM) ? APP_MEM : 64K }
ENTRY(_start)
SECTIONS {
  .text   : { KEEP(*(.header)) *(.text._start) *(.text .text.*) } > ram
  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > ram
  .data   : { *(.data .data.* .sdata .sdata.*) } > ram
  .draw   : { . = ALIGN(4); __draw_start = .; *(.draw) *(.drawdata) . = ALIGN(4); __draw_end = .; } > ram
  .once   : { *(.once) . = ALIGN(4); __once_end = .; } > ram
  .work (NOLOAD) : { . += WORK - (__once_end - __draw_start); } > ram
  .bss    : { *(.bss .bss.* .sbss .sbss.* COMMON) } > ram
  __mem_size = ALIGN(. + APP_STACK, 16);
  ASSERT(__mem_size <= LENGTH(ram), "Insights needs more than APP_MEM")
  /DISCARD/ : { *(.eh_frame) *(.comment) *(.riscv.attributes) *(.note.*) }
}
