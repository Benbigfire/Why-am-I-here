# D'où viennent les sons, et ce qu'on a le droit d'en faire

Tous permettent de vendre et de distribuer le jeu. Ce fichier doit accompagner le jeu (la licence de Freedoom le demande).
Les fichiers `SON_*.ogg` sont des mélanges faits par `source/sons.py` à partir de `source/brut/`.

| Fichiers de `source/brut` | Origine | Licence |
| --- | --- | --- |
| `*.mp3` | Bibliothèque `game-sound-effects` 0.2.5 : Kenney (kenney.nl), auteurs d'OpenGameArt et de Freesound | CC0 1.0 (domaine public) |
| `ambi_*.flac`, `misc_*.flac` | Sons fournis avec Sonic Pi | CC0 1.0 (domaine public) |
| `fd_*.wav` | Freedoom | BSD 3 clauses, texte ci-dessous |
| `voix_*.flac` | Voix de synthèse Supertonic 3, faites pour le jeu par `source/voix.py`. Aucune vraie personne n'est imitée | OpenRAIL-M : le résultat nous appartient, mais il faut dire que les voix sont faites par une machine |
| `bandit_*.flac`, `studio_*.flac` | Voix et bruits faits à la bouche, joués et enregistrés par Benjamin pour le jeu | À nous ; il a accepté le 2026-12-29 qu'elles soient publiques |
| Le reste (souffles, feu, notes graves, vent des tempêtes, entremonde) | Calculé par `source/outils.py`, `source/tempete.py` et `source/entremonde.py` | À nous |

Musiques des étages (`Art/musique/MUS_etage*.ogg`) : écrites pour le jeu, `Art/musique/source/etages.py`. Instruments : FluidR3 GM, de Frank Wen, licence MIT.
Air du pianiste (`Art/musique/MUS_piano_saloon.ogg`) : écrit pour le jeu, `Art/musique/source/piano.py`, mêmes instruments.
Musique de l'Ouest (`Art/musique/MUS_ouest.ogg`) : écrite pour le jeu, `Art/musique/source/ouest.py`, calculée, sauf les guitares et l'harmonica (FluidR3 GM). Musique bonus (`MUS_bonus_ouest.ogg`), pas encore jouée : `bonus_ouest.py`, calculée, avec la voix de Benjamin.
Musique de l'entremonde (`Art/musique/MUS_entre_*.ogg`) : écrite et calculée pour le jeu, sans échantillon, `Art/musique/source/entremonde.py`.

## À faire avant une sortie publique

- Steam demande de déclarer les contenus faits avec une IA : les voix en font partie.

## Freedoom

Copyright (c) 2001-2024 Contributors to the Freedoom project. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

* Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.
* Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.
* Neither the name of the Freedoom project nor the names of its
contributors may be used to endorse or promote products derived from
this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS “AS
IS” AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

For a list of contributors to the Freedoom project, see the file
CREDITS.
