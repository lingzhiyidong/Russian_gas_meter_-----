	.text
	.syntax unified
	.eabi_attribute	67, "2.09"	@ Tag_conformance
	.cpu	cortex-m0plus
	.eabi_attribute	6, 12	@ Tag_CPU_arch
	.eabi_attribute	7, 77	@ Tag_CPU_arch_profile
	.eabi_attribute	8, 0	@ Tag_ARM_ISA_use
	.eabi_attribute	9, 1	@ Tag_THUMB_ISA_use
	.eabi_attribute	34, 0	@ Tag_CPU_unaligned_access
	.eabi_attribute	17, 1	@ Tag_ABI_PCS_GOT_use
	.eabi_attribute	20, 2	@ Tag_ABI_FP_denormal
	.eabi_attribute	21, 0	@ Tag_ABI_FP_exceptions
	.eabi_attribute	23, 1	@ Tag_ABI_FP_number_model
	.eabi_attribute	24, 1	@ Tag_ABI_align_needed
	.eabi_attribute	25, 1	@ Tag_ABI_align_preserved
	.eabi_attribute	38, 1	@ Tag_ABI_FP_16bit_format
	.eabi_attribute	18, 2	@ Tag_ABI_PCS_wchar_t
	.eabi_attribute	26, 1	@ Tag_ABI_enum_size
	.eabi_attribute	14, 0	@ Tag_ABI_PCS_R9_use
	.file	"probe_upcom.c"
	.hidden	PROBE_UPCOM                     @ @PROBE_UPCOM
	.type	PROBE_UPCOM,%object
	.section	.rodata.PROBE_UPCOM,"a",%progbits
	.globl	PROBE_UPCOM
	.p2align	2, 0x0
PROBE_UPCOM:
	.long	1472                            @ 0x5c0
	.long	0                               @ 0x0
	.long	1000                            @ 0x3e8
	.long	1256                            @ 0x4e8
	.long	1258                            @ 0x4ea
	.long	1260                            @ 0x4ec
	.long	1262                            @ 0x4ee
	.long	1264                            @ 0x4f0
	.long	1265                            @ 0x4f1
	.long	1268                            @ 0x4f4
	.long	1272                            @ 0x4f8
	.long	1273                            @ 0x4f9
	.long	1274                            @ 0x4fa
	.long	1275                            @ 0x4fb
	.long	1276                            @ 0x4fc
	.long	1346                            @ 0x542
	.long	1347                            @ 0x543
	.long	1348                            @ 0x544
	.long	1349                            @ 0x545
	.long	1381                            @ 0x565
	.long	1413                            @ 0x585
	.long	1448                            @ 0x5a8
	.long	1452                            @ 0x5ac
	.long	1456                            @ 0x5b0
	.long	1457                            @ 0x5b1
	.long	1458                            @ 0x5b2
	.long	1459                            @ 0x5b3
	.long	1460                            @ 0x5b4
	.long	1461                            @ 0x5b5
	.long	1464                            @ 0x5b8
	.long	1468                            @ 0x5bc
	.long	1469                            @ 0x5bd
	.long	1470                            @ 0x5be
	.size	PROBE_UPCOM, 132

	.ident	"Component: Arm Compiler for Embedded 6.19 Tool: armclang [5e73cb00]"
	.section	".note.GNU-stack","",%progbits
	.ARM_attribute	16, 1	@ Tag_AV_eba
