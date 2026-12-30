"""Voix de base des boss, dites par une voix de synthèse (Supertonic 3, exécutée ici, sans internet).
Usage : python3 voix.py <dossier du modèle> [nom ...]     écrit brut/voix_<nom>.flac ; sons.py les transforme ensuite.
Les fichiers brut/voix_* sont gardés dans le dépôt : inutile de relancer ce script pour refaire les sons."""
import os, sys
import numpy as np, soundfile as sf
import sherpa_onnx as s
ICI = os.path.dirname(os.path.abspath(__file__)); D = sys.argv[1].rstrip('/') + '/'
MICA, PEINTRE, GEANT = 9, 8, 7   # numéros de voix du modèle (toutes masculines)
VOIX = {   # Micacaël et le peintre ont la voix de Benjamin (studio, dans sons.py)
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
