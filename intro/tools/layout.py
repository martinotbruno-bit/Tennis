"""Londres 1903 — place de la séquence d'ouverture dans la ROM du jeu (MMC3).

Le jeu lui laisse les banques 17 et 28 entières, la banque 21 après la
bande-annonce du Grand Martinot, la fin de la banque 7
(sa moitié haute comprise) et la fin de quelques autres banques. Ces régions
sont décrites ici une seule fois : gen_gfx.py y range les graphismes,
gen_cfg.py en tire la configuration de l'éditeur de liens de l'intro (ROM
autonome et morceaux pour le jeu) et le fragment de celle du jeu.

Pendant l'intro (à l'allumage, avant l'initialisation du jeu) :
- RAM de cartouche $6000-$77FF : le moteur (NMI, chargements, sprites,
  textes, musique, bibliothèque C), copié depuis la ROM au démarrage ;
  $7B00-$7F7F : dessins des sprites, police, banques des scènes ;
- $8000-$BFFF : le récit (banque 17), ou bien la page basse du récit (ses
  textes) et en $A000 les gros plans (page haute de la banque 7), ou bien
  une banque de graphismes le temps d'un chargement ;
- la NMI lit la musique en $8000 (page basse de la banque 28).
"""

S1_BANK = 17            # le récit (16 Ko)
S2_PAGE = 15            # gros plans, titre, la reine : page haute de la banque 7 ($A000)
MUS_BANK = 28           # musique au début de la banque 28 (page basse, lue en $8000)

# (nom, banque de 16 Ko, début, fin exclue) ; une banque n : pages 2n ($8000) et 2n + 1 ($A000)
REGIONS = [
    ('R17', 17, 0x8000, 0xBFF0),        # récit : textes d'abord (page basse), puis le code
    ('R7H', 7, 0xA000, 0xBFF0),         # démarrage en $A000, gros plans, la reine
    ('R7L', 7, 0x9780, 0xA000),         # (le jeu : banque 7 jusqu'à $977F)
    ('R21', 21, 0x90C0, 0xBFF0),        # (le jeu : bande-annonce du Grand Martinot, teaser.c, jusqu'à $90BF)
    ('R28', 28, 0x8000, 0xBFF0),        # musique d'abord (page basse), images du moteur
    # fins de banques du jeu (place libre moins une marge d'environ 64 octets)
    ('T24', 24, 0xBFF0 - 1056, 0xBFF0),
    ('T4', 4, 0xBFF0 - 928, 0xBFF0),
    ('T18', 18, 0xBFF0 - 928, 0xBFF0),
    ('T14', 14, 0xBFF0 - 976, 0xBFF0),
    ('T19', 19, 0xBFF0 - 912, 0xBFF0),
    ('T11', 11, 0xBFF0 - 560, 0xBFF0),
    ('T20', 20, 0xBFF0 - 336, 0xBFF0),
    ('T25', 25, 0xBFF0 - 640, 0xBFF0),
    ('T22', 22, 0xBFF0 - 528, 0xBFF0),
    ('T2', 2, 0xBFF0 - 272, 0xBFF0),
    ('T16', 16, 0xBFF0 - 48, 0xBFF0),
    ('T30', 30, 0xBFF0 - 64, 0xBFF0),
    ('T27', 27, 0xBFF0 - 48, 0xBFF0),
    ('T13', 13, 0xBFF0 - 32, 0xBFF0),
    ('T3', 3, 0xBFF0 - 32, 0xBFF0),
    ('T9', 9, 0xBFF0 - 32, 0xBFF0),
    ('T12', 12, 0xBFF0 - 32, 0xBFF0),
]

# réglages sauvegardés du jeu (stats.h : SaveOpts so, 'P' 'O', 24 réglages,
# somme) : l'intro y lit le réglage SON (n° 22 : 0 tout, 1 bruitages seuls,
# 2 aucun) ; adresse vérifiée par les tests du jeu
GAME_SO = 0x7855
GAME_NOPT = 24
GAME_OPT_SOUND = 22

# bloc de la banque 28 : musique (page basse, lue par la NMI en $8000), puis
# les images du moteur copiées en RAM de cartouche, puis des graphismes
MUS_SIZE = 0x0BC0
W1_SIZE = 0x1800        # moteur : $6000-$77FF
W2_SIZE = 0x0480        # $7B00-$7F7F
W2_META = 670           # dessins des sprites gardés en RAM de cartouche (le reste : page basse du récit)

# octets pris par le code et les données fixes de chaque région, avant les
# graphismes (vérifié par l'éditeur de liens : ajuster si une région déborde)
RESERVE = {'R17': 16100, 'R7H': 5000, 'R28': MUS_SIZE + W1_SIZE + W2_SIZE}
