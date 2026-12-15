/* Londres 1903 — séquence d'ouverture autonome : l'histoire, puis on recommence. */
#include "lib.h"
#include "story.h"

void main(void)
{
    set_bank(CODE_BANK);
    for (;;) {
        story();
        music_stop();
        fade = 4;
        pal_dirty = 1;
        wait_frame();
        ppu_off();
    }
}
