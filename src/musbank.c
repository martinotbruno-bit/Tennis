/* Royal Martinot — lancement d'une musique (3.12 : déplacé de la banque
   fixe, pleine, dans la banque des musiques ; relais music_play, audio.c).
   Les pistes du morceau sont copiées en RAM de cartouche : la NMI les lit
   quelle que soit la banque en place. */
#include "audio.h"
#include "game.h"
#include "app.h"
#include <string.h>
extern const u8 *trk_ptr[4], *trk_start[4];
extern u8 trk_timer[8], music_loop, mel_duty, harm_duty;
extern const u8 * const song_trk[20][4];
extern const u8 song_loop[20], song_duty[20][2];
extern const u16 song_len[20][4];
extern u8 mus_buf[], audio_lock, music_cur, snd_mode;
void music_stop(void);
u16 __fastcall__ music_play_f(u16 a)
{
    u8 k, id = (u8)a;
    u16 o = 0;
    const u8 *src;
    audio_lock = 1;
    music_stop();
    music_cur = id;
    if (snd_mode || !id || id > MUS_ROCK) { audio_lock = 0; return 0; }   /* musique coupée (réglage SON) */
    music_loop = song_loop[id];
    mel_duty = song_duty[id][0];
    harm_duty = song_duty[id][1];
    for (k = 0; k < 4; ++k) {
        src = song_trk[id][k];
        if (!src) continue;
        trk_ptr[k] = trk_start[k] = mus_buf + o;
        trk_timer[k << 1] = 1;
        memcpy(mus_buf + o, src, song_len[id][k]);   /* copie rapide (bibliothèque, assembleur) */
        o += song_len[id][k];
    }
    audio_lock = 0;
    return 0;
}
