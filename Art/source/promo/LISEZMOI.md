# Images promotionnelles

Six scènes (`scenes.py`) avec les modèles du jeu, au style BD. `ARC_BASE` = dossier du dépôt où `styliser.py` a créé `Art/bd`. Il faut `pip install bpy openexr scipy pillow` et ffmpeg.

- Image fixe : `python3 rendre.py mage capsule fixe seule=.55 q=20` (formats : capsule, hero, large pour le mage)
- Boucle : `python3 rendre.py mage capsule film/mage_capsule images=36 q=6 sur=1.25` (reprend où elle en était ; deux calculs à la fois au plus, 5 Go chacun)
- Logo : `python3 logo.py` (police Grenze Gotisch, licence OFL)
- Titre et montage : `python3 monter.py fixes`, `python3 monter.py film mage capsule`
