# Native executable resources: application icon and its named group.
	.section .orsrc$00000000,"dr"
	.globl rsrc_directory
rsrc_directory:
	.long 0, 0
	.short 0, 0, 0, 2
	.long 3, 0x80000000 + (.Licons - rsrc_directory)
	.long 14, 0x80000000 + (.Lgroups - rsrc_directory)
.Licons:
	.long 0, 0
	.short 0, 0, 0, 1
	.long 1, 0x80000000 + (.Licon_languages - rsrc_directory)
.Lgroups:
	.long 0, 0
	.short 0, 0, 1, 0
	.long 0x80000000 + (.Lgroup_name - rsrc_directory)
	.long 0x80000000 + (.Lgroup_languages - rsrc_directory)
.Licon_languages:
	.long 0, 0
	.short 0, 0, 0, 1
	.long 1033, .Licon_data - rsrc_directory
.Lgroup_languages:
	.long 0, 0
	.short 0, 0, 0, 1
	.long 1033, .Lgroup_data - rsrc_directory
.Licon_data:
	.rva rsrc_icon_1
	.long rsrc_icon_1_size, 0, 0
.Lgroup_data:
	.rva rsrc_idi_icon1
	.long 20, 0, 0
.Lgroup_name:
	.short 9
	.short 73, 68, 73, 95, 73, 67, 79, 78, 49
