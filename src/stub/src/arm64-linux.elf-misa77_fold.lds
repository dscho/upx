OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)

SECTIONS
{
  .text 0 : { *(.text) *(.text.*) *(.rodata*) . = ALIGN(4); }
}
