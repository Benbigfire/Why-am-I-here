// Les icônes de la carte (ArcCarteCore.cpp) : un jeton de pâte cerné d'encre et de blanc, un dessin simple dessus, lisible à 32 pixels.
//   node Art/source/carte_icones.js            refait toutes les images Art/icones/carte/T_Carte_<nom>.png (demande playwright)
//   node Art/source/carte_icones.js eglise     une seule
// Pour en ajouter une : une ligne dans ICONES (couleur du jeton, dessin dans un carré de 100 de côté). Puis Outils/ath.ps1 -Importer.
const { chromium } = require('playwright'), path = require('path');
const N = '#2A1B22', C = '#FFF6E0', J = '#FFC94A', B = '#8A5534', R = '#D2473B', G = '#CFC8C6';
const t = (d, f = C, e = 5) => `<path d="${d}" fill="${f}" stroke="${N}" stroke-width="${e}" stroke-linejoin="round" stroke-linecap="round"/>`;
const l = (d, c = N, e = 5) => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${e}" stroke-linejoin="round" stroke-linecap="round"/>`;
const o = (x, y, r, f = C, e = 5) => `<circle cx="${x}" cy="${y}" r="${r}" fill="${f}" stroke="${N}" stroke-width="${e}"/>`;
const etoile = (x, y, r, n, k) => 'M' + Array.from({ length: 2 * n }, (_, i) => { const a = Math.PI * (i / n - .5), q = i % 2 ? r * k : r; return `${(x + q * Math.cos(a)).toFixed(1)} ${(y + q * Math.sin(a)).toFixed(1)}`; }).join('L') + 'Z';
const ICONES = {
  eglise: ['#8C7BC0', t('M28 78V52L50 36L72 52V78Z') + t('M40 46V32L50 22L60 32V46Z') + l('M50 22V8M43 14H57', C, 6) + t('M43 78V66Q50 56 57 66V78Z', B)],
  saloon: ['#C8453A', l('M66 42H78Q82 42 82 46V60Q82 64 78 64H66', N, 12) + l('M66 42H78Q82 42 82 46V60Q82 64 78 64H66', C, 5) + t('M28 34H68V76Q68 80 64 80H32Q28 80 28 76Z', J) + l('M41 46V68M55 46V68') + t('M24 36Q22 24 34 25Q40 14 50 21Q60 14 65 24Q76 26 71 37Q66 42 60 37Q54 42 48 37Q40 43 36 37Q28 42 24 36Z')],
  sherif: ['#4A78B0', t(etoile(50, 50, 34, 5, .48), J) + o(50, 51, 8, C, 4)],
  hotel: ['#8662A8', t('M18 36V76M18 62H82V76') + t('M20 50H82V66H20Z', R) + t('M22 50Q22 40 32 40H40Q46 40 46 50Z') + t('M46 50Q48 40 58 40H74Q82 40 82 50Z', R) + l('M18 30V78M82 60V78', N, 7)],
  banque: ['#5F954B', t('M40 30Q18 52 22 70Q24 82 50 82Q76 82 78 70Q82 52 60 30Z', '#E8C38A') + t('M36 18Q50 26 64 18L58 32H42Z', '#E8C38A') + l('M60 48Q50 40 43 48Q41 56 50 57Q60 59 57 67Q50 74 41 66M50 39V75', N, 5.5)],
  magasin: ['#E09B2D', t('M26 48H74V80H26Z') + t('M20 24H80L86 44Q80 54 74 46Q68 54 62 46Q56 54 50 46Q44 54 38 46Q32 54 26 46Q20 54 14 44Z', R) + l('M38 26L36 45M62 26L64 45', C, 6) + t('M44 80V60H58V80Z', B)],
  barbier: ['#4FA3A0', l('M32 20L62 62M68 20L38 62', N, 13) + l('M32 20L62 62M68 20L38 62', C, 6) + o(34, 70, 11, 'none', 12) + o(66, 70, 11, 'none', 12) + `<circle cx="34" cy="70" r="11" fill="none" stroke="${R}" stroke-width="5"/><circle cx="66" cy="70" r="11" fill="none" stroke="${R}" stroke-width="5"/>`],
  ecurie: ['#95603A', l('M34 78Q18 46 32 30Q50 14 68 30Q82 46 66 78', N, 24) + l('M34 78Q18 46 32 30Q50 14 68 30Q82 46 66 78', G, 14) + [[31, 66], [27, 47], [37, 30], [63, 30], [73, 47], [69, 66]].map(([x, y]) => `<circle cx="${x}" cy="${y}" r="3.4" fill="${N}"/>`).join('')],
  entrepot: ['#7C8A5A', t('M22 28H78V78H22Z', '#D59A58') + l('M22 42H78M22 64H78M27 64L73 42') + l('M22 28H78V78H22Z')],
  pompes: ['#5B5566', t('M38 14H62L74 36L62 86H38L26 36Z', B) + l('M50 28V60M39 39H61', C, 7)],
  distillerie: ['#E0729C', t('M30 50L10 34Q6 50 12 66Z', J) + t('M70 50L90 34Q94 50 88 66Z', J) + o(50, 50, 23, C) + `<path d="M50 27Q62 38 50 50Q38 62 50 73A23 23 0 0 1 50 27" fill="${R}"/><path d="M50 27A23 23 0 0 1 73 50Q62 60 50 50Q62 38 50 27" fill="#6FB2C9"/>` + `<circle cx="50" cy="50" r="23" fill="none" stroke="${N}" stroke-width="5"/>`],
  puits: ['#5E9CC0', t('M28 56H72V82H28Z', G) + l('M28 69H72M42 56V69M58 69V82', N, 4) + l('M32 56V34M68 56V34', N, 7) + t('M18 36L50 14L82 36Z', R) + l('M50 36V46', N, 4) + t('M43 45H57L55 55H45Z', B, 4)],
  cimetiere: ['#7A9A78', t('M30 80V40Q30 18 50 18Q70 18 70 40V80Z', G) + l('M50 32V58M40 42H60', N, 6) + t('M18 80Q26 70 36 78Q50 68 64 78Q74 70 82 80Z', '#6E9B48')],
  chateau_eau: ['#5E9CC0', l('M34 54L26 84M66 54L74 84M30 70H70', N, 7) + t('M28 32H72V58H28Z', '#D59A58') + l('M43 34V56M57 34V56', N, 4) + t('M22 33L50 12L78 33Z', R)],
  eolienne: ['#D98A4E', l('M50 42L36 86M50 42L64 86M41 70H59', N, 7) + Array.from({ length: 6 }, (_, i) => `<g transform="rotate(${i * 60} 50 38)">${t('M47 34L41 11H59L53 34Z', C, 4)}</g>`).join('') + o(50, 38, 7, R, 4)],
  carcasse: ['#D98A4E', t('M30 44Q8 42 10 20Q18 32 34 30Q42 24 50 24Q58 24 66 30Q82 32 90 20Q92 42 70 44Q70 60 61 66L58 82Q50 88 42 82L39 66Q30 60 30 44Z') + `<ellipse cx="40" cy="47" rx="6" ry="7" fill="${N}"/><ellipse cx="60" cy="47" rx="6" ry="7" fill="${N}"/>` + l('M46 74V78M54 74V78', N, 4)],
  campement: ['#7C9E4A', t('M50 22L88 78H12Z') + t('M50 38L64 78H36Z', B) + l('M50 22L44 12M50 22L56 12', N, 6)],
  pont: ['#8E4B35', t('M10 58Q50 26 90 58V72Q50 42 10 72Z', '#D59A58') + l('M26 47V60M38 42V54M50 40V52M62 42V54M74 47V60', N, 4) + l('M10 50Q50 16 90 50', N, 6) + l('M22 84Q32 76 42 84T62 84T82 84', '#9AD0E0', 6)],
  route: ['#5F954B', l('M50 24V88', N, 14) + l('M50 26V86', '#B1774A', 6) + t('M26 20H70L84 32L70 44H26Z') + t('M74 50H36L22 61L36 72H74Z', J)],
  etabli: ['#C8453A', t('M44 42H56V88H44Z', B) + t('M22 20H66Q82 22 84 36L66 38V44H22Z', G)],
  gare: ['#5B5566', t('M20 44H56V30H50V20H82V30H78V68H20Z', R) + t('M24 44V26H38V44Z', N, 3) + t('M58 34H72V46H58Z') + o(34, 72, 10, J) + o(64, 72, 10, J) + l('M14 86H86', C, 5)],
  lieu: ['#E09B2D', t('M50 86Q22 54 24 40Q26 16 50 16Q74 16 76 40Q78 54 50 86Z', R) + o(50, 40, 10)],
  // la tour
  tresor: ['#8E4B35', t('M18 46Q18 26 38 26H62Q82 26 82 46Z', J) + t('M18 46H82V76H18Z', '#D59A58') + t('M43 40H57V56H43Z', G, 4)],
  porte: ['#4A78B0', t('M28 84V40Q28 16 50 16Q72 16 72 40V84Z', B) + l('M43 24V82M57 24V82', N, 4) + o(64, 54, 4, J, 3)],
  escalier: ['#4A78B0', t('M16 80V64H34V50H52V36H70V22H84V80Z')],
  marchand: ['#5F954B', o(50, 50, 28, J, 6) + `<circle cx="50" cy="50" r="19" fill="none" stroke="#C98A1E" stroke-width="4"/>` + l('M50 38V62', '#C98A1E', 8)],
  boss: ['#8C2A2A', t('M22 46Q20 18 50 18Q80 18 78 46Q78 60 66 64V80H34V64Q22 60 22 46Z') + `<circle cx="38" cy="46" r="8" fill="${N}"/><circle cx="62" cy="46" r="8" fill="${N}"/>` + l('M43 68V80M50 68V80M57 68V80M50 54V58', N, 4)],
};
// ce qui n'est pas un lieu : sans jeton
const SIGNES = {
  inconnu: `<circle cx="50" cy="50" r="37" fill="#FFF6E0" stroke="#8C7B66" stroke-width="6" stroke-dasharray="13 9"/><path d="M36 40Q37 26 51 26Q65 27 64 39Q63 47 55 51Q50 54 50 60M50 74V74.5" fill="none" stroke="#8C7B66" stroke-width="10" stroke-linecap="round"/>`,
  ennemi: `<circle cx="50" cy="50" r="36" fill="#D2342A" stroke="#fff" stroke-width="22"/><circle cx="50" cy="50" r="34" fill="#D2342A" stroke="${N}" stroke-width="12"/>`,
  demande: `<g stroke-linejoin="round"><path id="b" d="M14 14H86V68H62L50 90L38 68H14Z" fill="none" stroke="#fff" stroke-width="18"/><path d="M14 14H86V68H62L50 90L38 68H14Z" fill="${J}" stroke="${N}" stroke-width="8"/></g><path d="M50 26V44M50 56V56.5" stroke="${N}" stroke-width="12" stroke-linecap="round"/>`,
  quete: `<g stroke-linejoin="round" stroke-linecap="round"><path d="M26 92V12M26 14L84 32L26 52Z" fill="none" stroke="#fff" stroke-width="20"/><path d="M26 92V12" stroke="${N}" stroke-width="12"/><path d="M26 14L84 32L26 52Z" fill="${J}" stroke="${N}" stroke-width="8"/></g>`,
};
const jeton = ([c, d]) => `<path d="M50 3Q80 2 93 24Q103 50 91 76Q76 98 49 97Q20 98 7 75Q-3 50 9 24Q22 3 50 3Z" fill="${c}" stroke="#fff" stroke-width="11"/><path d="M50 3Q80 2 93 24Q103 50 91 76Q76 98 49 97Q20 98 7 75Q-3 50 9 24Q22 3 50 3Z" fill="${c}" stroke="${N}" stroke-width="5"/><path d="M14 34Q24 11 48 10" fill="none" stroke="#fff" stroke-opacity=".45" stroke-width="5" stroke-linecap="round"/><g transform="translate(3 3) scale(.94)">${d}</g>`;
(async () => {
  const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 256, height: 256 } });
  const voulus = process.argv.slice(2);
  for (const [n, d] of [...Object.entries(ICONES).map(([a, i]) => [a, jeton(i)]), ...Object.entries(SIGNES)]) {
    if (voulus.length && !voulus.includes(n)) continue;
    await p.setContent(`<body style="margin:0;background:transparent"><svg width="256" height="256" viewBox="-8 -8 116 116">${d}</svg>`);
    await p.screenshot({ path: path.join(__dirname, '../icones/carte', `T_Carte_${n}.png`), omitBackground: true });
  }
  await b.close();
})();
