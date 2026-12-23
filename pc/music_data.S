#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.balign 16
.global music_menu
music_menu:
.incbin "pc/generated/music_menu.pcm"
.balign 16
.global music_outskirts
music_outskirts:
.incbin "pc/generated/music_outskirts.pcm"
.balign 16
.global music_pause
music_pause:
.incbin "pc/generated/music_pause.pcm"
.balign 16
.global music_yard
music_yard:
.incbin "pc/generated/music_yard.pcm"
.balign 16
.global music_boot
music_boot:
.incbin "pc/generated/music_boot.pcm"
.balign 16
.global music_rush
music_rush:
.incbin "pc/generated/music_rush.pcm"
#ifndef _WIN32
.section .note.GNU-stack,"",%progbits
#endif

