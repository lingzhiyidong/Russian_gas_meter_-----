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
	.file	"probe_addr.c"
	.hidden	PROBE_ADDR                      @ @PROBE_ADDR
	.type	PROBE_ADDR,%object
	.section	.rodata.PROBE_ADDR,"a",%progbits
	.globl	PROBE_ADDR
	.p2align	2, 0x0
PROBE_ADDR:
	.long	455                             @ 0x1c7
	.long	471                             @ 0x1d7
	.long	487                             @ 0x1e7
	.long	503                             @ 0x1f7
	.long	519                             @ 0x207
	.long	52383                           @ 0xcc9f
	.long	52384                           @ 0xcca0
	.long	56728                           @ 0xdd98
	.long	56729                           @ 0xdd99
	.long	62849                           @ 0xf581
	.long	62850                           @ 0xf582
	.long	64950                           @ 0xfdb6
	.long	454                             @ 0x1c6
	.long	426                             @ 0x1aa
	.long	446                             @ 0x1be
	.long	254                             @ 0xfe
	.long	173                             @ 0xad
	.long	180                             @ 0xb4
	.long	187                             @ 0xbb
	.long	192                             @ 0xc0
	.long	205                             @ 0xcd
	.long	215                             @ 0xd7
	.long	234                             @ 0xea
	.long	243                             @ 0xf3
	.size	PROBE_ADDR, 96

	.ident	"Component: Arm Compiler for Embedded 6.19 Tool: armclang [5e73cb00]"
	.section	".note.GNU-stack","",%progbits
	.ARM_attribute	16, 1	@ Tag_AV_eba
