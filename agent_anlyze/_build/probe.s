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
	.file	"probe_eep.c"
	.hidden	PROBE_SAFE                      @ @PROBE_SAFE
	.type	PROBE_SAFE,%object
	.section	.rodata.PROBE_SAFE,"a",%progbits
	.globl	PROBE_SAFE
	.p2align	2, 0x0
PROBE_SAFE:
	.long	0                               @ 0x0
	.long	34                              @ 0x22
	.long	38                              @ 0x26
	.long	40                              @ 0x28
	.long	42                              @ 0x2a
	.long	48                              @ 0x30
	.long	50                              @ 0x32
	.long	52                              @ 0x34
	.long	54                              @ 0x36
	.long	56                              @ 0x38
	.long	60                              @ 0x3c
	.long	69                              @ 0x45
	.long	76                              @ 0x4c
	.long	95                              @ 0x5f
	.long	100                             @ 0x64
	.long	173                             @ 0xad
	.long	180                             @ 0xb4
	.long	187                             @ 0xbb
	.long	192                             @ 0xc0
	.long	205                             @ 0xcd
	.long	215                             @ 0xd7
	.long	234                             @ 0xea
	.long	243                             @ 0xf3
	.long	254                             @ 0xfe
	.long	338                             @ 0x152
	.long	426                             @ 0x1aa
	.long	446                             @ 0x1be
	.long	454                             @ 0x1c6
	.long	455                             @ 0x1c7
	.long	24                              @ 0x18
	.long	24                              @ 0x18
	.long	84                              @ 0x54
	.long	20                              @ 0x14
	.long	8                               @ 0x8
	.long	8                               @ 0x8
	.long	73                              @ 0x49
	.long	19                              @ 0x13
	.long	7                               @ 0x7
	.long	7                               @ 0x7
	.long	5                               @ 0x5
	.long	13                              @ 0xd
	.long	10                              @ 0xa
	.long	11                              @ 0xb
	.long	9                               @ 0x9
	.long	5                               @ 0x5
	.long	88                              @ 0x58
	.long	20                              @ 0x14
	.long	27                              @ 0x1b
	.long	2161                            @ 0x871
	.long	181                             @ 0xb5
	.long	255                             @ 0xff
	.long	300                             @ 0x12c
	.long	7                               @ 0x7
	.long	43948                           @ 0xabac
	.size	PROBE_SAFE, 216

	.ident	"Component: Arm Compiler for Embedded 6.19 Tool: armclang [5e73cb00]"
	.section	".note.GNU-stack","",%progbits
	.ARM_attribute	16, 1	@ Tag_AV_eba
