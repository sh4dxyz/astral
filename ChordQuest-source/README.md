# Chord Quest

Générateur MIDI d'accords et d'arpèges au look de vieux RPG (pixel art, fond gris tramé, fenêtres de dialogue).
Il ne produit **aucun son** : il transforme les notes de ton piano roll en accords ou en arpèges et les **envoie
en MIDI vers un autre VST** (Serum, Vital, Sytrus…), dans l'esprit de Xfer Cthulhu.

![Chord Quest](docs/ui_playing.png)

Fenêtre fixe de 720×420 (pixel art 360×210 agrandi ×2, sans lissage). Interface en anglais.

## Fonctionnement

```
note dans le piano roll  →  accord mappé sur cette touche  →  (arpège, optionnel)  →  MIDI OUT  →  ton synthé
```

### CHORDS
- **Touches blanches = degrés de la tonalité** choisie avec KEY + SCALE : C = I, D = ii, E = iii, F = IV, G = V, A = vi, B = vii°
  (en ré majeur, la touche C joue D, la touche D joue Em…). **Touches noires = accords empruntés** : C# = bII, D# = bIII,
  F# = #IV, G# = bVI, A# = bVII. L'octave de la note jouée donne l'octave de l'accord.
- **BANK** = la couleur des accords (KEY et SCALE s'appliquent à toutes les banques sauf *Custom*) :
  - *Scale Triads* / *7ths* / *9ths* : accords de la gamme, simples ou enrichis.
  - Banques RPG : *Heroic*, *Mystic Forest*, *Tavern*, *Sorrow*, *Final Dungeon*, *Royal Castle*, *Desert Ruins*,
    *Ice Kingdom*, *Haunted Manor*, *Sky Temple*, *Lo-Fi Inn*.
  - *Custom* : tes propres accords (fixes, non transposés par KEY).
- **ROOT / TYPE** : modifient l'accord de la touche sélectionnée (cliquer sur une touche du mini-clavier).
  Modifier une banque toute prête la copie automatiquement dans *Custom*.
- **LEARN** : sélectionne une touche, clique sur LEARN, joue un accord puis relâche toutes les touches. L'accord est enregistré sur cette touche.
- **VOICE** : Close, Open, Drop 2, Wide, **Smooth** (voice leading : chaque accord prend le renversement qui bouge le moins depuis le précédent). **INV** (renversements), **OCT**, **STRUM** (accord égrené, 0–100 ms).
- Noms d'accords et notes orthographiés selon la tonalité (E majeur = E-G#-B, Ab = Ab-C-Eb) et chiffrage romain de la touche (I, ii, V, bVII, II6, vii°…).

### ARPEGGIO
- Calé sur le **tempo et la position de lecture du DAW**. Transport à l'arrêt, il suit quand même le BPM du DAW.
- **RATE** : 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32. Réglages **OCT** (1–4), **GATE** et **SWING**.
- Modes classiques : Up, Down, Up & Down, Down & Up, Random, As Played, Converge, Diverge, Chord.
- Modes **RPG Melody** : Harp Prelude, Town Theme, Battle Run, Fanfare, Dungeon Crawl, Overworld, Crystal Cave,
  Boss Battle, Inn Lullaby, Airship. Ce sont des motifs mélodiques originaux qui suivent les notes de l'accord
  (avec notes de passage dans la gamme).
- La carte mélodique (*melody map*) affiche le motif sur l'accord courant et le pas en cours.

### Le mage
Quand la souris survole un réglage, un nom de catégorie, une touche, la carte mélodique ou une entrée des listes (banques, modes d'arpège), le mage se met à parler : sa bouche s'anime, il se balance, sa gemme pulse, et il explique en anglais la fonction de l'élément, mot à mot dans la boîte de dialogue.

### Raccourcis souris
- Cliquer sur une valeur ouvre la liste ; les flèches ◀ ▶ et la molette font défiler les valeurs.
- Glisser sur une barre pour la régler ; double-clic pour revenir à la valeur par défaut.

## Utilisation dans FL Studio
1. Charger **Chord Quest** comme générateur sur un canal, et ton synthé sur un autre.
2. Chord Quest → roue dentée (*Plugin options*) → section **MIDI** → **Output port** = `1`.
3. Synthé → roue dentée → **MIDI** → **Input port** = `1`.
4. Écrire ou jouer les notes **sur le canal Chord Quest** : le synthé joue les accords et arpèges.

Sur Mac, utilise la version **VST3** dans FL Studio (le port de sortie MIDI y est géré). La version AU est fournie pour les autres hôtes.

## Récupérer le plugin

### Option A : build automatique (GitHub Actions)
Chaque push lance `.github/workflows/build.yml`, qui produit :
- **ChordQuest-macOS.zip** : VST3 + AU + application Standalone, Universal (Apple Silicon et Intel), avec `install_mac.command`.
- **ChordQuest-Windows** : VST3 x64 + Standalone.

Sur Mac : télécharger l'artefact, dézipper, double-cliquer sur `install_mac.command`. Le script copie les plugins dans
`~/Library/Audio/Plug-Ins` et retire la quarantaine macOS. Ensuite, dans FL Studio : *Options → Manage plugins → Find installed plugins*.

### Option B : compiler sur ton Mac
```bash
xcode-select --install      # une fois
brew install cmake          # une fois
./scripts/build_mac.sh      # compile, teste et installe VST3 + AU
```

## Développement
- `Source/core` : moteur MIDI, théorie (gammes, banques, noms d'accords), paramètres. Ne dépend pas de JUCE.
- `Source/ui` : rendu pixel art logiciel (police bitmap 5×7, tramage Bayer) et interactions. Ne dépend pas de JUCE.
- `Source/plugin` : couche JUCE (processeur VST3/AU, éditeur qui affiche l'image ×2).
- `tests/engine_tests.cpp` : tests du moteur et de la théorie (`ctest`).
- `tests/plugin_integration.cpp` : test du vrai processeur + éditeur JUCE (clics simulés, MIDI vérifié, sauvegarde d'état, LEARN, arp).
- `tools/render_preview.cpp` : génère des captures PNG de l'interface sans DAW.

Construit avec [JUCE 8](https://juce.com) (téléchargé automatiquement par CMake ; licence AGPLv3 ou commerciale selon la distribution).
