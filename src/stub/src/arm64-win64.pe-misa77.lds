OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)

SECTIONS
{
  MISA77_CODE 0 : { *(.text) *(.text.*) *(.rodata*) . = ALIGN(4); }
}
