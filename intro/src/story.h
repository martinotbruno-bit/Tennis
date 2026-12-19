/* Londres 1903 — l'histoire (story.c) et les scènes de la reine (royal.c) */
void story(void);
void knight(void);
void finale(void);

/* vig.c (page haute de la banque 7) */
enum { V_NONE, V_PANIC, V_HERO, V_LAUGH, V_STUN, V_RAT, V_EAGER };
extern u8 tick;
void title(void);
void vig_run(u16 n, u8 mode);
void vignette(u8 bank, const u8 *chr, const u8 *nt, const u8 *pal,
              const char *a, const char *b, u16 n, u8 mode);
/* relais (res.s) : le récit appelle la page haute de la banque 7 par eux */
void title_f(void);
void vig_run_f(u16 n, u8 mode);
void vignette_f(u8 bank, const u8 *chr, const u8 *nt, const u8 *pal,
                const char *a, const char *b, u16 n, u8 mode);
void knight_f(void);
void finale_f(void);
