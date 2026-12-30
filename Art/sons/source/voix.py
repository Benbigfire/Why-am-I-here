"""Voix de base des boss, dites par une voix de synthèse (Supertonic 3, exécutée ici, sans internet).
Usage : python3 voix.py <dossier du modèle> [nom ...]     écrit brut/voix_<nom>.flac ; sons.py les transforme ensuite.
Les fichiers brut/voix_* sont gardés dans le dépôt : inutile de relancer ce script pour refaire les sons."""
import os, sys
import numpy as np, soundfile as sf
import sherpa_onnx as s
ICI = os.path.dirname(os.path.abspath(__file__)); D = sys.argv[1].rstrip('/') + '/'
MICA, PEINTRE, GEANT = 9, 8, 7   # numéros de voix du modèle (toutes masculines)
VOIX = {
    # Micacaël : la question et la réponse sont dites par Benjamin (studio, dans sons.py) ; ici, le reste
    'mica_ah1': (MICA, .5, 'Aaaaaaah !'), 'mica_ah2': (8, .5, 'Aaaaaah !'), 'mica_fin': (MICA, .75, 'Nou... pi... la...'), 'mica_arrive': (MICA, .85, 'Je suis Micacaël !'),
    'mica_han1': (MICA, .9, 'Han !'), 'mica_han2': (8, .9, 'Hein !'), 'mica_han3': (6, .9, 'Rah !'),
    # Le peintre : son baratin est aussi de Benjamin
    'peintre_rire1': (PEINTRE, 1.05, 'Hon hon hon hon !'), 'peintre_rire2': (5, 1.0, 'Ho ho ho ho ho !'), 'peintre_colere1': (PEINTRE, 1.2, 'Sacrebleu ! Mon tablou !'), 'peintre_colere2': (PEINTRE, 1.25, 'Oh ! Quel scandalou !'), 'peintre_colere3': (PEINTRE, 1.2, 'Nom de nom de nom !'),
    'peintre_saut': (PEINTRE, 1.0, 'Et hop là !'), 'peintre_han1': (PEINTRE, 1.0, 'Hop !'), 'peintre_han2': (PEINTRE, 1.0, 'Tiens !'), 'peintre_han3': (PEINTRE, 1.0, 'Paf !'),
    'peintre_fin': (PEINTRE, .9, 'Oh... mon tablou...'),
    # Guerrier et maître de forge : seulement des souffles et des cris
    'forge_han1': (GEANT, .8, 'Hmpf !'), 'forge_han2': (GEANT, .8, 'Hargh !'), 'forge_han3': (MICA, .7, 'Rrrah !'), 'forge_rage': (GEANT, .5, 'Raaaaaaaah !'),
    'cri_munch1': (0, .45, 'Aaaaaaaah !'), 'cri_munch2': (3, .45, 'Iiiiiaaaaah !'), 'cri_munch3': (1, .45, 'Oooooooh !'), 'pleure1': (GEANT, .7, 'Hou hou hou hou...'), 'pleure2': (GEANT, .7, 'Bouhou hou...'),
}
t = s.OfflineTts(s.OfflineTtsConfig(model=s.OfflineTtsModelConfig(num_threads=4, supertonic=s.OfflineTtsSupertonicModelConfig(
    duration_predictor=D + 'duration_predictor.onnx', text_encoder=D + 'text_encoder.onnx', vector_estimator=D + 'vector_estimator.onnx', vocoder=D + 'vocoder.onnx',
    tts_json=D + 'tts.json', unicode_indexer=D + 'unicode_indexer.bin', voice_style=D + 'voice.bin'))))
for nom, (qui, vite, texte) in VOIX.items():
    if len(sys.argv) > 2 and nom not in sys.argv[2:]: continue
    g = s.GenerationConfig(); g.num_steps = 14; g.extra = {'lang': 'fr'}; g.sid = qui; g.speed = vite
    a = t.generate(texte, g); x = np.array(a.samples); on = np.flatnonzero(np.abs(x) > .03 * np.abs(x).max()); x = x[max(0, on[0] - 800):on[-1] + 2500]
    sf.write(os.path.join(ICI, 'brut', f'voix_{nom}.flac'), x / np.abs(x).max() * .9, a.sample_rate); print(f'{nom} {len(x) / a.sample_rate:.2f}', end=' | ', flush=True)
