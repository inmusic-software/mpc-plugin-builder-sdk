La base est déjà sérieuse : 16 bandes TPT SVF du 4e ordre, 4–6 % d'un cœur ARMv7, macros bidirectionnelles non destructives avec état `"VOCB"`, sibilances isolées et 44 paramètres calés pile sur 4 onglets.

Pour passer de « très bon vocodeur MPC » à « arme absolue que personne ne pourra lâcher », voici ce qui manque vraiment — sans éclater ton budget CPU ni ta grille de 4 onglets.

### 1. Les 4 « game-changers » qui tiennent dans tes enums existants

* **Harmonisation diatonique intelligente dans `Pitch Trk**` : aujourd'hui, `Pitch Trk` quantifie en `Minor` ou `Major` sur `Root`, tandis que `Chord` empile un voicing fixe (`Minor`, `Major`, `Min7`, `Maj7`, `Sus4`). Si tu chantes une mélodie en Do mineur avec `Chord = Minor`, le planing parallèle sonne faux dès que tu touches le IIIe ou le VIe degré. Ajouter un mode diatonique (où la qualité de l'accord s'adapte automatiquement au degré chanté : i, ii°, III, iv, v, VI, VII) transforme le mode `Internal` en harmoniseur polyphonique façon Imogen Heap / TC-Helicon **sans MIDI**.
* **Un 4e mode `Self` dans `Mode**` : en plus de `L->R`, `R->L` et `Internal`, un mode où l'entrée alimente *à la fois* l'analyse et le porteur (après `Car Drive`). Tu poses le plugin sur n'importe quel bus batterie, sample polyphonique ou synthé sans monter de Submix, et tu obtiens un formant-shifter / destructeur spectral / robotiseur instantané via `Formant`, `Matrix`, `Ring Mod` et `Stutter` pour zéro DSP en plus.
* **Des ondes sales dans `Wave` + des accords sombres dans `Chord**` : `Saw`, `Pulse`, `Saw+Pls` et `Super` restent sages. Ajouter **Hard-Sync** (où `Pulse W` balaye l'oscillateur esclave) et **FM 2-op métallique** (où `Pulse W` dose l'index FM) fait exploser les harmoniques hautes — intelligibilité rasoir et gros grain Daft Punk / cyberpunk garanti. Côté `Chord`, il manque `Min9`, `Dim7` et un voicing `Phryg` (b2/5) qui collent beaucoup mieux à l'identité Cylon que du `Maj7`.
* **Avance d'accords déclenchée au silence/transitoire (contournement du zéro MIDI)** : automatiser `Root` (`C1..C6`, 61 pas sur un potard) et `Chord` au tactile sur MPC est fastidieux. Un mini-stepper de progressions d'accords (4 accords) qui avance soit à la mesure, soit à chaque nouvelle phrase détectée par le `Gate` permet de chanter un refrain complet sur une seule piste en mode `Internal`.



### 2. La finition DSP qui sépare un bon VST d'une légende hardware

* **Enveloppes pondérées par bande (Band-Scaled Release)** : si les 16 bandes partagent exactement les mêmes temps d'`Attack` (`0.5..100 ms`) et de `Release` (`5..1000 ms`), descendre sous 20 ms sur les bandes graves (80–300 Hz) crée de l'ondulation d'enveloppe (buzz d'intermodulation AM) qui ramollit le bas. Un plancher de lissage progressif sur le bas du spectre tout en gardant le haut ultra-sec augmente immédiatement le punch et la clarté.
* **Sub-oscillateur hors banc de filtres (Broadband Sub)** : un banc 16 bandes massacre toujours la phase du sous-grave. Faire suivre au `Sub` (`-1 octave`) l'enveloppe globale large bande de la voix — plutôt que de le coincer dans la bande #1 — donne un bas massif et droit comme un I sur de gros monitors.
* **Passe-haut sur le retour du `Ensemble` VP-330** : les 3 bandes sous 250 Hz sont déjà verrouillées en mono pour `Width` et le `Chop` est bien placé avant `Ensemble`. Si le signal wet du chorus BBD n'est pas filtré passe-haut vers 160–200 Hz, il déphase le grave dès qu'on pousse `Ens Mix` ou la macro `VP CHORUS`.
* **Plosives en plus des sibilances** : le passe-haut à 6,5 kHz gère proprement les `s, t, f, ch`, mais sur du rap, de la voix parlée sèche ou des drums, un micro-détecteur de transitoires sur les plosives (`p, b, k`) qui injecte une brève impulsion de bruit filtré fait percer les mots dans un mix dense.



### 3. Ergonomie MPC & identité Cylon poussée au bout

* **Un vrai balayage stéréo « Visor » sur la macro `CYLON**` : visuellement l'œil rouge scanne de gauche à droite, mais la macro ne pilote que `Ring Mod`, `Band W`, `Car Drive` et `Formant`. Y coupler un léger balayage panoramique ou de phase synchronisé au tempo lie directement le son au visuel.
* **Crossfade doux sur `Freeze**` : lisser la transition `Off/On` sur quelques dizaines de millisecondes évite les sauts brusques et permet de « jouer » `Freeze` en performance live comme un effet de sustain rythmique.
* **Mapping MPC Sample (Knob FX) à revoir** : sur les 6 potards (`Formant | Root | Mix` + `SHIFT` : `Chord | Release | Mode`), aucune des 8 macros Cylon n'est accessible. Sacrifier `Release` au profit d'un accès macro (ou d'un morph `CYLON` / `STUTTER`) rend la version Knob FX dix fois plus fun en jeu direct.
* **Specs manquantes dans `MANUAL.md**` : documenter la plage exacte et la loi d'espacement des 16 bandes (Hz min/max, log ou ERB/Bark) ainsi que le niveau cible de l'AGC crédibilise immédiatement l'architecture auprès des ingénieurs du son et sound designers.