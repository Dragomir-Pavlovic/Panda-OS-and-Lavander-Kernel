ENTRY(_start)

SECTIONS {
	. = 2M;			/* Kernel start's on 1MB in RAM */

	.text : ALIGN(4K)
	{
		*(.multiboot)
		*(.text)
	}
	.rodata : ALIGN(4K)
	{
		*(.rodata)
	}
	.data : ALIGN(4K)
	{
		*(.data)
	}
	.bss : ALIGN(4K)
	{
		*(COMMON)
		*(.bss)
	}
}
