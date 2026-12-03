ENTRY(_start)

SECTIONS {
	. = 1M;			/* Kernel start's on 1MB in RAM */

	.text BLOCK(4K) : ALIGN(4K) {
		*(.multiboot)
		*(.text)
	}
	.rodata BLOCK(4K) : ALIGN(4K) { *(.rodata) }
	.data BLOCK(4k) : ALIGN(4K) { * (.data) }
	.bss BLOCK(4K) : ALIGN(4K) { *(COMMON) *(.bss) }
}
