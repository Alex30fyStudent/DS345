/* Report hook and lightbar colour callback for the DS345 DualSense touch gesture payload. */
	.section .text.start,"ax"
	.globl _start
_start:
	mflr	0
	std	0,16(1)
	stdu	1,-128(1)
	std	2,40(1)
	bl	1f
1:	mflr	3
	addi	3,3,_start-1b
	addi	4,3,stub_table-_start
	bl	payload_entry
	nop
	ld	2,40(1)
	addi	1,1,128
	ld	0,16(1)
	mtlr	0
	blr

report_stub:
	mflr	0
	bl	2f
2:	mflr	7
	mtlr	0
	addi	7,7,_start-2b
	b	ds5g_report

light_stub:				/* light(dev, port, battery, base) */
	mflr	0
	bl	3f
3:	mflr	6
	mtlr	0
	addi	6,6,_start-3b
	b	ds5g_light

	.balign 8
stub_table:
	.quad report_stub-_start, light_stub-_start
