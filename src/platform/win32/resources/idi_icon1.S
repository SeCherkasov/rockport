# .rsrc: RT_GROUP_ICON/IDI_ICON1/1033, the group of the executable's own
# icon, 20 bytes: one image, 256x256 in 32 bits, RT_ICON 1. Written by
# tools/nfsre/iconsrc.py together with icon_1.S; `make datasrc` leaves it
# out of its comparison.

	.section .orsrc$000013C8,"dr"
	.globl rsrc_idi_icon1
rsrc_idi_icon1:
	.short 0, 1, 1
	.byte 0, 0, 0, 0
	.short 1, 32
	.long rsrc_icon_1_size
	.short 1
	# 4 bytes up to the next resource
	.byte 0x00, 0x00, 0x00, 0x00
