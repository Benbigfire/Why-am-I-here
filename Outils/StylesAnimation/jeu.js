import * as T from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';

// ---- Réglages ----------------------------------------------------------------------------------
const FILM = new URLSearchParams(location.search).get('film') || window.FILM; // rendu image par image, pour la vidéo
const STYLES = ['Actuel', 'Moelleux', 'Nerveux', 'Comédien'];
const MOTS = ['Le jeu tel qu\'il est aujourd\'hui, à 20 poses par seconde.', 'Une boule de pâte : tout rebondit, s\'écrase et dépasse.',
	'Bas, rapide, tendu : le coup claque et tout s\'arrête une fraction de seconde.', 'Il en fait trop : grands élans, dérapages, il réagit à tout.', 'Les quatre styles font la même chose, en même temps.'];
const HEROS = [
	{ id: 'guerrier', nom: 'Guerrier', c: '#d8513c', base: ['taille', .18], sort: ['marteau', .32], loin: 0, fx: '#ffc27a', sortFx: '#b9c4cc' },
	{ id: 'mage', nom: 'Mage', c: '#8a55d6', base: ['trait', .16], sort: ['boule_feu', .42], loin: 1, fx: '#b58cff', sortFx: '#ff7a28' },
	{ id: 'clerc', nom: 'Clerc', c: '#3f7fc4', base: ['masse', .20], sort: ['marteau_sacre', .32], loin: 0, fx: '#ffe07a', sortFx: '#ffe07a' },
	{ id: 'archer', nom: 'Archer', c: '#3f9450', base: ['tir', .17], sort: ['explosive', .38], loin: 1, fx: '#e6d3a0', sortFx: '#ff8c26' },
	{ id: 'necromancien', nom: 'Nécromancien', c: '#7a2c3c', base: ['drain', .12], sort: ['lance_sang', .28], loin: 1, fx: '#c02840', sortFx: '#c02840' },
	{ id: 'musicien', nom: 'Musicien', c: '#1d9a94', base: ['accord', .16], sort: ['pinata', .35], loin: 1, fx: '#4fe0d0', sortFx: '#ff6fb0' },
];
const JOINTS = ['racine', 'corps', 'tete', 'visage', 'bras_g', 'bras_d', 'arme', 'bouclier', 'jambe_g', 'jambe_d'];
const FACES = ['neutre', 'attaque', 'touche', 'mort', 'content', 'peur'];
const SAUT = .55, SOMMET = 1.3, VITESSE = 4.6, CANAL = [2.3, 4.3], FOND = -.42, BORD = { x0: -5.2, x1: 7.4, z0: -3.6, z1: 4.2 };
const $ = i => document.getElementById(i), clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const vers = (v, c, k, dt) => c + (v - c) * Math.exp(-k * dt);
const tour = a => { a = (a + Math.PI) % (2 * Math.PI); return (a < 0 ? a + 2 * Math.PI : a) - Math.PI; };

// ---- Scène -------------------------------------------------------------------------------------
const R = new T.WebGLRenderer({ antialias: true, preserveDrawingBuffer: !!FILM });
$('scene').append(R.domElement);
R.shadowMap.enabled = true; R.shadowMap.type = T.PCFSoftShadowMap;
R.toneMapping = T.ACESFilmicToneMapping; R.toneMappingExposure = 1.15;
const S = new T.Scene(); S.background = new T.Color('#141b20'); S.fog = new T.Fog('#141b20', 15, 26);
S.add(new T.HemisphereLight('#8fb2cf', '#2a2420', 1.25));
const soleil = new T.DirectionalLight('#ffd9b0', 2.7); soleil.castShadow = true; soleil.shadow.mapSize.set(1024, 1024);
Object.assign(soleil.shadow.camera, { left: -6, right: 6, top: 6, bottom: -6, near: 1, far: 30 }); soleil.shadow.bias = -.0006; soleil.shadow.normalBias = .02; S.add(soleil, soleil.target);
const contre = new T.DirectionalLight('#5fa0d8', 1.5); contre.position.set(-4, 4, -6); S.add(contre);
const cam = new T.PerspectiveCamera(30, 1, .1, 60);
const argile = (c, e = 0) => new T.MeshStandardMaterial({ color: c, roughness: .82, emissive: c, emissiveIntensity: e });

function peau(m) { // couleur par sommet, l'alpha donne la lueur, comme dans le jeu
	m.castShadow = m.receiveShadow = true;
	m.material = new T.MeshStandardMaterial({ vertexColors: true, roughness: .78 });
	m.material.onBeforeCompile = s => {
		s.fragmentShader = s.fragmentShader.replace('#include <emissivemap_fragment>', 'totalEmissiveRadiance=vColor.rgb*vColor.a*1.5;')
			.replace('#include <opaque_fragment>', '#include <opaque_fragment>\n gl_FragColor.a=1.;');
	};
}
const charge = {}, chargeur = new GLTFLoader();
const modele = id => charge[id] ||= chargeur.loadAsync(`modeles/${id}.glb`).then(g => {
	const o = { root: g.scene, n: {}, r: {} };
	g.scene.traverse(m => { if (m.name) { o.n[m.name] = m; o.r[m.name] = m.position.clone(); } if (m.isMesh) peau(m); });
	return o;
});

// Sol en grosses briques, canal, eau.
{
	const g = new T.BoxGeometry(.94, .3, .62, 3, 2, 3), p = g.attributes.position; // coins arrondis à la main
	for (let i = 0; i < p.count; i++) { const v = new T.Vector3().fromBufferAttribute(p, i), k = Math.max(0, Math.hypot(v.x / .47, v.z / .31) - 1.12); p.setXYZ(i, v.x * (1 - k * .12), v.y - (v.y > 0 ? k * .12 : 0), v.z * (1 - k * .12)); }
	g.computeVertexNormals();
	const L = [], h = (a, b) => { const v = Math.sin(a * 127.1 + b * 311.7) * 43758.5; return v - Math.floor(v); };
	for (let j = -9; j < 13; j++) for (let i = -9; i < 13; i++) { const x = i + (j & 1 ? .5 : 0), z = j * .66; let a = x - .5, b = x + .5; const g0 = CANAL[0] - .32, d0 = CANAL[1] + .32; if (a < g0 && b > g0) b = g0; else if (a < d0 && b > d0) a = d0; else if (a >= g0 && b <= d0) continue; if (b - a < .12) continue; L.push([(a + b) / 2, -.15 + h(i, j) * .03 - .02, z, h(j, i), 0, b - a]); }
	for (let j = -14; j < 19; j++) for (const [x, r] of [[CANAL[0] - .16, 0], [CANAL[1] + .16, 0]]) L.push([x, -.135, j * .48, h(j, x), 1]);
	const I = new T.InstancedMesh(g, argile('#ffffff'), L.length), M = new T.Matrix4(), q = new T.Quaternion(), c = new T.Color();
	L.forEach((b, i) => { q.setFromEuler(new T.Euler((b[3] - .5) * .03, (b[4] ? Math.PI / 2 : 0) + (b[3] - .5) * .05, 0)); M.compose(new T.Vector3(b[0], b[1], b[2]), q, new T.Vector3(b[4] ? .5 : b[5], 1, b[4] ? .5 : 1)); I.setMatrixAt(i, M); I.setColorAt(i, c.setHSL(.57 + b[3] * .03, .1, (b[4] ? .33 : .21) + b[3] * .06)); });
	I.receiveShadow = true; S.add(I);
	const sous = new T.Mesh(new T.PlaneGeometry(40, 40), argile('#10171b')); sous.rotation.x = -Math.PI / 2; sous.position.y = -.75; S.add(sous);
}
const eau = new T.Mesh(new T.PlaneGeometry(CANAL[1] - CANAL[0], 16, 10, 60), new T.MeshStandardMaterial({ color: '#2fb5b0', roughness: .25, emissive: '#0d5f62', emissiveIntensity: .6, transparent: true, opacity: .82, flatShading: true }));
eau.rotation.x = -Math.PI / 2; eau.position.set((CANAL[0] + CANAL[1]) / 2, -.2, 0); S.add(eau);

// ---- Effets --------------------------------------------------------------------------------------
const boule = new T.IcosahedronGeometry(1, 1), MIETTES = 90, miettes = [], mm = new T.InstancedMesh(boule, argile('#ffffff'), MIETTES); mm.castShadow = true; mm.frustumCulled = false; S.add(mm);
let miette = 0; for (let i = 0; i < MIETTES; i++) { miettes.push({ v: 0 }); mm.setColorAt(i, new T.Color('#fff')); }
let graine = 7; const hasard = () => (graine = (graine * 16807) % 2147483647) / 2147483647;
function eclats(p, n, c, force = 2, taille = .07, haut = 2) {
	for (let i = 0; i < n; i++) { const a = hasard() * 6.28, f = force * (.4 + hasard() * .8), k = miette++ % MIETTES;
		miettes[k] = { v: 1, d: 1.5 + hasard(), p: p.clone(), u: new T.Vector3(Math.cos(a) * f, haut * (.5 + hasard()), Math.sin(a) * f), t: taille * (.5 + hasard()) }; mm.setColorAt(k, new T.Color(c)); }
	mm.instanceColor.needsUpdate = true;
}
const anneaux = [...Array(5)].map(() => { const m = new T.Mesh(new T.TorusGeometry(1, .07, 8, 40), argile('#fff', .5)); m.rotation.x = -Math.PI / 2; m.visible = false; m.v = 0; S.add(m); return m; });
let anneau = 0; function onde(x, z, r, c) { const m = anneaux[anneau++ % 5]; m.position.set(x, .06, z); m.material.color.set(c); m.material.emissive.set(c); m.v = 1; m.r = r; }
const tirs = []; function tir(de, c, r) { const m = new T.Mesh(boule, argile(c, .6)); m.castShadow = true; m.position.copy(de); m.r = r; m.c = c; S.add(m); tirs.push(m); }

/** Traînée de l'arme : un ruban entre les dernières positions du manche et de la pointe. */
class Ruban {
	constructor() { this.n = 30; this.p = []; const g = new T.BufferGeometry(); g.setAttribute('position', new T.BufferAttribute(new Float32Array(this.n * 6), 3)); g.setAttribute('color', new T.BufferAttribute(new Float32Array(this.n * 8), 4)); const i = []; for (let k = 0; k < this.n - 1; k++) i.push(k * 2, k * 2 + 1, k * 2 + 2, k * 2 + 1, k * 2 + 3, k * 2 + 2); g.setIndex(i);
		this.m = new T.Mesh(g, new T.MeshBasicMaterial({ vertexColors: true, transparent: true, side: T.DoubleSide, depthWrite: false, toneMapped: false })); this.m.frustumCulled = false; S.add(this.m); }
	pas(a, b, k, c) { const o = this.p[0], u = this.p[4]; if (o && u) for (let i = 1; i < 4; i++) { const t = i / 4, f = (P, Q, N) => { const v = N.clone().lerp(P, t), m = N.clone().sub(Q).add(P).multiplyScalar(.5).sub(N.clone().add(P).multiplyScalar(.25)); return v.addScaledVector(m, 2 * t * (1 - t) * .5); }; this.p.unshift([f(a, u[0], o[0]), f(b, u[1], o[1]), o[2] + (k - o[2]) * t]); } this.p.unshift([a, b, k]); this.p.length = Math.min(this.p.length, this.n); const P = this.m.geometry.attributes.position, C = this.m.geometry.attributes.color; const col = new T.Color(c).lerp(new T.Color('#fff'), .35);
		for (let i = 0; i < this.n; i++) { const q = this.p[Math.min(i, this.p.length - 1)], f = 1 - i / (this.n - 1); P.setXYZ(i * 2, ...q[0]); P.setXYZ(i * 2 + 1, ...q[1]); C.setXYZW(i * 2, col.r, col.g, col.b, 0); C.setXYZW(i * 2 + 1, col.r, col.g, col.b, q[2] * f * f * .6); } P.needsUpdate = C.needsUpdate = true; }
}

// ---- Partie --------------------------------------------------------------------------------------
let A, monde, H, hero = 0, style = 4, temps = 0, secousse = 0;
const J = { x: 0, z: 2, y: 0, vx: 0, vz: 0, lacet: Math.PI, taux: 0, saut: -1, suspendu: 0, frappe: null, bloque: 0, mouille: 0, vu: 0, pousse: 0, enAir: false, vy: 0 };
const manche = { x: 0, z: 0 };
const vues = STYLES.map(() => ({ pose: null, reste: 0, ruban: new Ruban(), bout: null }));
const G = { x: -2.7, z: 1.5, hx: -2.7, hz: 1.5, vx: 0, vz: 0, t: 9, k: 0, a: 0 }, caisse = { x: -1.2, z: -1.6, vx: 0 }, coffre = { x: 6.6, z: .6, o: 0, t: -1 };

const actifs = () => style === 4 ? [0, 1, 2, 3] : [style];
function joue(id, w, actuel) { for (let s = 0; s < 4; s++) { const g = s ? id : actuel; if (g) A.ccall('play', 'number', ['number', 'string', 'number'], [s, g, w]); } }
const cible = () => { const d = Math.hypot(G.x - J.x, G.z - J.z); return d < 7 ? [G.x - J.x, G.z - J.z, d] : null; };

function sauter() { if (J.saut >= 0 || J.bloque > 0 || J.frappe?.lourd) return; J.saut = 0; J.suspendu = 0; J.attaqueEnAir = false; const v = Math.hypot(manche.x, manche.z);
	if (v > .2) { J.vx = manche.x / v * 5.4; J.vz = manche.z / v * 5.4; } joue('saut', 0, null); eclats(new T.Vector3(J.x, .05, J.z), 6, '#8d9aa0', 1.4, .05, .8); }
function attaquer(quoi) {
	const h = HEROS[hero];
	if (J.saut >= 0) {
		if (J.attaqueEnAir || J.saut < .04) return;
		const reste = SAUT - J.saut, w = h.loin ? .2 : reste; if (reste < .16) return;
		J.attaqueEnAir = true; if (h.loin) J.suspendu = .16;
		J.frappe = { t: w, air: true, loin: h.loin, sort: quoi === 'sort' }; joue('saut_attaque', w, h.base[0]);
		const c = cible(); if (c) { if (!h.loin) { const k = Math.min(1, (c[2] - 1.1) / c[2]) / reste; J.vx = c[0] * k; J.vz = c[1] * k; } J.vise = Math.atan2(c[0], c[1]); }
		return;
	}
	if (J.frappe || J.bloque > 0) return;
	if (Math.hypot(coffre.x - J.x, coffre.z - J.z) < 1.9 && coffre.t < 0) { J.bloque = 1.0; J.vise = Math.atan2(coffre.x - J.x, coffre.z - J.z); coffre.t = 0; joue('coffre', .6, 'relique'); return; }
	const [id, w] = h[quoi]; J.frappe = { t: w, loin: h.loin || quoi === 'sort', sort: quoi === 'sort', lourd: w > .25 }; joue(id, w, id);
	const c = cible(); if (c) J.vise = Math.atan2(c[0], c[1]);
}
function touche(force, c) { const d = Math.hypot(G.x - J.x, G.z - J.z) || 1; G.vx = (G.x - J.x) / d * force; G.vz = (G.z - J.z) / d * force; G.t = 0; G.k = force / 5; eclats(new T.Vector3(G.x, .7, G.z), 10, c, 2.4, .075); }
function frapper(f) {
	const h = HEROS[hero], c = f.sort ? h.sortFx : h.fx, d = new T.Vector3(Math.sin(J.lacet), 0, Math.cos(J.lacet));
	if (f.loin) { tir(new T.Vector3(J.x, J.y + .85, J.z).addScaledVector(d, .8), c, f.sort ? .3 : f.air ? .2 : .13); return; }
	const p = new T.Vector3(J.x, .1, J.z).addScaledVector(d, 1.1);
	if (f.air) { onde(p.x, p.z, 1.9, c); eclats(p, 16, '#8d9aa0', 3, .09, 3); secousse = 1; }
	if (Math.hypot(G.x - p.x, G.z - p.z) < (f.air ? 1.9 : 1.25)) { touche(f.air ? 6 : 3.4, c); secousse = Math.max(secousse, .35); }
}

function avance(dt) {
	temps += dt;
	const suit = $('demo').dataset.on === '1' ? pilote(dt) : null, mx = suit ? suit.x : manche.x, mz = suit ? suit.z : manche.z;
	if (suit) { manche.x = mx; manche.z = mz; }
	J.bloque = Math.max(0, J.bloque - dt);
	const enAir = J.saut >= 0, force = Math.min(1, Math.hypot(mx, mz)), dansEau = !enAir && J.x > CANAL[0] + .1 && J.x < CANAL[1] - .1;
	// vitesse
	let v = VITESSE * force; if (J.frappe) v *= J.frappe.lourd ? .15 : .4; if (dansEau) v *= .5; if (J.pousse > .3) v *= .45; if (J.bloque > 0) v = 0;
	const n = Math.hypot(mx, mz) || 1; if (!enAir) { J.vx = vers(J.vx, mx / n * v, 13, dt); J.vz = vers(J.vz, mz / n * v, 13, dt); }
	J.x += J.vx * dt; J.z += J.vz * dt;
	// saut
	const avant = J.y;
	if (enAir) { const haut = J.suspendu > 0 && J.saut > .2; if (haut) J.suspendu -= dt; J.saut += haut ? dt * .1 : dt; const u = J.saut / SAUT; J.y = SOMMET * 4 * u * (1 - u);
		if (u >= 1) { J.saut = -1; J.y = 0; eclats(new T.Vector3(J.x, .05, J.z), 8, J.x > CANAL[0] && J.x < CANAL[1] ? '#58d6d0' : '#8d9aa0', 1.8, .06, 1); } }
	if (J.saut < 0) J.y = vers(J.y, J.x > CANAL[0] && J.x < CANAL[1] ? FOND : 0, 22, dt);
	J.vy = dt > 0 ? (J.y - avant) / dt : 0;
	// murs : assez vite, on s'y écrase
	const mur = J.z < BORD.z0 ? 'z0' : J.z > BORD.z1 ? 'z1' : J.x < BORD.x0 ? 'x0' : J.x > BORD.x1 ? 'x1' : null;
	if (mur) { const ax = mur[0], vit = Math.abs(J['v' + ax]); J[ax] = BORD[mur]; if (vit > 3 && (mur === 'z0' || mur === 'x0') && !J.frappe && J.bloque <= 0 && !enAir) { J.bloque = .55; joue('mur', .05, null); eclats(new T.Vector3(J.x - (ax === 'x' ? .4 : 0), 1, J.z - (ax === 'z' ? .4 : 0)), 9, '#9aa7ad', 1.6, .07, 1.4); secousse = .5; J.vise = ax === 'x' ? -Math.PI / 2 : Math.PI; } J['v' + ax] = 0; }
	// caisse, coffre, gobelin
	let dx = J.x - caisse.x, dz = J.z - caisse.z; let contact = 0;
	if (Math.abs(dx) < .86 && Math.abs(dz) < .86 && J.y < .75) { if (Math.abs(dx) > Math.abs(dz)) { const s = Math.sign(dx); if (Math.abs(mx) > .3 && Math.sign(mx) !== s) { contact = 1; caisse.x = clamp(J.x - s * .86, -4.6, 1.7); } J.x = caisse.x + s * .86; } else { const s = Math.sign(dz) || 1; if (Math.abs(mz) > .3 && Math.sign(mz) !== s) { contact = 1; caisse.z = clamp(J.z - s * .86, -2.6, 3.6); } J.z = caisse.z + s * .86; } }
	J.pousse = vers(J.pousse, contact, 14, dt);
	for (const [o, r] of [[G, .85], [coffre, 1.15]]) { dx = J.x - o.x; dz = J.z - o.z; const d = Math.hypot(dx, dz) || 1; if (d < r) { J.x = o.x + dx / d * r; J.z = o.z + dz / d * r; } }
	// direction du regard du corps
	let but = J.lacet; if (J.frappe || J.bloque > 0 || J.attaqueEnAir) but = J.vise ?? J.lacet; else if (force > .1) but = Math.atan2(mx, mz); 
	const l0 = J.lacet; J.lacet = tour(J.lacet + tour(but - J.lacet) * (1 - Math.exp(-(J.frappe ? 26 : 13) * dt))); J.taux = vers(J.taux, dt > 0 ? tour(J.lacet - l0) / dt : 0, 25, dt); if (!J.frappe && !enAir && J.bloque <= 0) J.vise = undefined; if (!enAir) J.attaqueEnAir = false;
	// coup qui part
	if (J.frappe) { J.frappe.t -= dt; if (J.frappe.t <= 0 || J.frappe.air && !J.frappe.loin && J.saut < 0) { const f = J.frappe; J.frappe = null; if (f.air || !f.lourd) ; frapper(f); if (f.lourd) J.bloque = .22; else if (f.air && !f.loin) J.bloque = .35; } }
	// eau
	if (dansEau) { J.mouille = Math.min(1, J.mouille + dt * 3); if (Math.hypot(J.vx, J.vz) > .5 && hasard() < dt * 14) eclats(new T.Vector3(J.x, -.15, J.z), 2, '#58d6d0', .8, .05, 1.6); }
	else if (J.mouille > .5 && !enAir && !J.frappe && (force < .1 || J.mouille > 0 && (J.sec = (J.sec || 0) + dt) > .25)) { J.mouille = 0; J.sec = 0; if (J.bloque <= 0) { joue('ebroue', 0, null); eclats(new T.Vector3(J.x, .8, J.z), 18, '#58d6d0', 2.6, .05, 1.8); } }
	// ce qui l'intéresse
	const pts = [[G.x, G.z, 5.5], [coffre.x, coffre.z, 4], [caisse.x, caisse.z, 2.2]].map(p => ({ d: Math.hypot(p[0] - J.x, p[1] - J.z) / p[2], a: Math.atan2(p[0] - J.x, p[1] - J.z) })).sort((a, b) => a.d - b.d)[0];
	const regard = -tour(pts.a - J.lacet) * 57.3, interet = pts.d < 1 ? 1 : 0, dg = Math.hypot(G.x - J.x, G.z - J.z);
	if (dg > 6) J.vu = 0; else if (dg < 4.6 && !J.vu) { J.vu = 1; if (!J.frappe && !enAir && force < .1 && temps > 1) joue('surprise', 0, null); }
	const c = Math.cos(J.lacet), s = Math.sin(J.lacet), bordD = Math.min(Math.abs(J.x - CANAL[0]), Math.abs(J.x - CANAL[1])), bord = !dansEau && !enAir && bordD < .34 && force < .1 ? 1 : 0;
	A._input((J.vx * s + J.vz * c) * 100, (-J.vx * c + J.vz * s) * 100, J.vy * 100, -J.taux * 57.3, enAir && J.saut >= 0 ? 1 : 0, dansEau ? 1 : 0, J.pousse, bord, Math.abs(regard) > 115 ? 0 : regard, interet);
	for (const i of actifs()) { const w = vues[i]; w.reste += dt; if (i || !w.pose || w.reste >= .05) { const p = A._update(i, w.reste) >> 2; w.pose = A.HEAPF32.slice(p, p + 101); w.reste = 0; } }
	// monde
	G.t += dt; G.vx = vers(G.vx, clamp((G.hx - G.x) * 1.2, -1, 1), 5, dt); G.vz = vers(G.vz, clamp((G.hz - G.z) * 1.2, -1, 1), 5, dt); G.x += G.vx * dt; G.z += G.vz * dt;
	if (coffre.t >= 0) { const o = coffre.t; coffre.t += dt; if (o < .6 && coffre.t >= .6) { eclats(new T.Vector3(coffre.x, .9, coffre.z + .2), 22, '#ffd25a', 1.7, .07, 4); } coffre.o = coffre.t < .6 ? Math.max(0, Math.sin(coffre.t * 60) * .04) : coffre.t < 4.5 ? 1 - Math.exp(-6 * (coffre.t - .6)) * Math.cos((coffre.t - .6) * 16) : Math.max(0, 1 - (coffre.t - 4.5) * 4); if (coffre.t > 5) coffre.t = -1; }
	for (let i = tirs.length; i--;) { const m = tirs[i], b = new T.Vector3(G.x, .7, G.z).sub(m.position), d = b.length(); m.position.addScaledVector(b.normalize(), Math.min(d, 13 * dt)); m.scale.setScalar(m.r * (1 + .12 * Math.sin(temps * 50))); if (d < .5) { touche(m.r > .25 ? 6 : 3.4, m.c); if (m.r > .15) onde(G.x, G.z, m.r * 5, m.c); secousse = Math.max(secousse, m.r); S.remove(m); tirs.splice(i, 1); } }
	const M = new T.Matrix4(), q = new T.Quaternion(); miettes.forEach((e, i) => { if (e.v > 0) { e.v -= dt * e.d; e.u.y -= 9 * dt; e.p.addScaledVector(e.u, dt); if (e.p.y < .03 && !(e.p.x > CANAL[0] && e.p.x < CANAL[1])) { e.p.y = .03; e.u.multiplyScalar(.5); e.u.y *= -.4; } } const t = e.v > 0 ? e.t * Math.min(1, e.v * 2.5) : 0; mm.setMatrixAt(i, M.compose(e.p || new T.Vector3(), q, new T.Vector3(t, t, t))); }); mm.instanceMatrix.needsUpdate = true;
	for (const m of anneaux) { m.v = Math.max(0, m.v - dt * 3); m.visible = m.v > 0; const k = m.r * (1 - m.v ** 3) + .2; m.scale.set(k, k, m.v * 1.6 + .05); }
	secousse = Math.max(0, secousse - dt * 5);
	const e = eau.geometry.attributes.position; for (let i = 0; i < e.count; i++) e.setZ(i, .035 * Math.sin(e.getX(i) * 4 + temps * 2) + .03 * Math.sin(e.getY(i) * 3 - temps * 2.6)); e.needsUpdate = true;
}

// Démo : la même promenade pour tout le monde, tant qu'on ne touche à rien.
const PAS = [{ a: .8 }, { va: [-1.1, .6] }, { a: .9 }, { f: 'attaque' }, { a: .75 }, { f: 'attaque' }, { a: .9 }, { f: 'sort' }, { a: 1.5 },
	{ va: [.6, -.3], fin: 1, t: 'Attaque en saut' }, { va: [-.2, -.6], fin: 1 }, { va: [-.7, .1], fin: 1 }, { f: 'saut' }, { a: .13 }, { f: 'attaque' }, { a: 1.5 },
	{ va: [.3, .4], fin: 1, t: 'Pousser une caisse' }, { va: [.3, -1.6], fin: 1 }, { va: [-1.6, -1.6], lent: 1 }, { a: .2 }, { va: [-.8, -.3], fin: 1, t: 'Foncer dans un mur' }, { va: [-1.6, .1], fin: 1 }, { va: [-7, .1], mur: 1 }, { a: 1.1 },
	{ va: [0, .1], fin: 1, t: 'Au bord de l\'eau, puis le saut' }, { va: [2.05, .4] }, { a: 1.1 }, { va: [.4, .4], fin: 1 }, { va: [1.7, .6], fin: 1 }, { f: 'saut' }, { va: [4.9, .6], fin: 1 }, { va: [5.45, .6], t: 'Ouvrir un coffre' }, { f: 'attaque' }, { a: 1.9 },
	{ va: [4.9, .7], fin: 1, t: 'Traverser l\'eau, puis s\'ébrouer' }, { va: [3.3, .7], fin: 1, lent: 1 }, { va: [1.3, .8] }, { a: 1.2 }, { va: [.2, .6], fin: 1, t: 'Attaque en saut' }, { va: [-.5, .8], fin: 1 }, { f: 'saut' }, { a: .15 }, { f: 'attaque' }, { a: 1.4 }, { va: [.4, -.2] }];
const COURT = [{ a: .35, t: 'Attaque, sort, attaque en saut' }, { f: 'base' }, { a: .75 }, { f: 'sort' }, { a: 1.1 }, { va: [.3, -.3], fin: 1 }, { va: [-.5, 0], fin: 1 }, { f: 'saut' }, { a: .13 }, { f: 'base' }, { a: 1.2 }];
let liste = PAS, pas = 0, attente = 0;
function relance() { pas = 0; attente = 0; Object.assign(J, { x: .4, z: -.2, y: 0, vx: 0, vz: 0, lacet: 0, saut: -1, frappe: null, bloque: 0, mouille: 0, vu: 1, sec: 0, vise: undefined }); Object.assign(caisse, { x: -1.2, z: -1.6 }); coffre.t = -1; coffre.o = 0; Object.assign(G, { x: G.hx, z: G.hz, vx: 0, vz: 0, t: 9 }); }
function pilote(dt) {
	const p = liste[pas]; if (!p) { relance(); return { x: 0, z: 0 }; }
	attente += dt;
	if (p.a) { if (attente >= p.a) { pas++; attente = 0; } return J.saut >= 0 ? { x: manche.x, z: manche.z } : { x: 0, z: 0 }; }
	if (p.f) { p.f === 'saut' ? sauter() : attaquer(p.f); pas++; attente = 0; return { x: manche.x, z: manche.z }; }
	const dx = p.va[0] - J.x, dz = p.va[1] - J.z, d = Math.hypot(dx, dz);
	if (d < (p.fin ? .3 : .13) || attente > 3 || p.mur && J.bloque > 0) { pas++; attente = 0; return p.fin ? { x: dx / d, z: dz / d } : { x: 0, z: 0 }; }
	const k = p.fin || p.mur ? 1 : clamp(d * 1.4, .25, 1); return { x: dx / d * k, z: dz / d * k };
}

// ---- Dessin --------------------------------------------------------------------------------------
const cv = (F, i) => { const o = i * 10; return [new T.Vector3(-F[o + 1], F[o + 2], F[o]).multiplyScalar(.01), new T.Quaternion(F[o + 4], -F[o + 5], -F[o + 3], F[o + 6]), new T.Vector3(F[o + 8], F[o + 9], F[o + 7])]; };
function poser(F) {
	const [rl, rq, rs] = cv(F, 0), g = H.root; g.position.set(J.x, J.y, J.z); g.rotation.y = J.lacet;
	for (let i = 1; i < 10; i++) { const [l, q, s] = cv(F, i), nm = JOINTS[i];
		for (const k of nm === 'visage' ? FACES.map(f => 'visage_' + f) : [nm]) { const m = H.n[k]; if (!m) continue; if (nm === 'visage') m.visible = k === 'visage_' + FACES[F[100]];
			const b = H.r[k].clone().add(l); if (nm === 'tete') s.multiplyScalar(1.22);
			if (i === 1 || i > 7) { m.position.copy(b.multiply(rs).applyQuaternion(rq).add(rl)); m.quaternion.copy(rq).multiply(q); m.scale.copy(rs).multiply(s); } else { m.position.copy(b); m.quaternion.copy(q); m.scale.copy(s); } } }
	g.updateMatrixWorld(true);
}
const larg = () => FILM ? window.innerWidth : document.documentElement.clientWidth, haut = () => window.innerHeight;
let HAUT = 0; const suivi = new T.Vector3(0, .8, 1);
let dernierTrait = 0;
function dessine(dt) {
	const W = larg(), Hh = haut() - HAUT; R.setScissorTest(true);
	suivi.set(vers(suivi.x, J.x - (Math.hypot(G.x - J.x, G.z - J.z) < 3 ? .45 : 0), 5, dt), vers(suivi.y, .85 + Math.max(0, J.y) * .5, 9, dt), vers(suivi.z, J.z, 5, dt));
	soleil.position.copy(suivi).add(new T.Vector3(4, 9, 5)); soleil.target.position.copy(suivi);
	monde.g.root.position.set(G.x, 0, G.z); { const k = G.k * Math.exp(-4 * G.t), w = Math.sin(G.t * 24) * k; monde.g.root.rotation.set(-k * .5 * Math.cos(G.t * 13), Math.atan2(J.x - G.x, J.z - G.z), w * .25); monde.g.root.scale.set(1 + w * .25, 1 - w * .3 + Math.sin(temps * 4) * .02, 1 + w * .25); for (const f of FACES) if (monde.g.n['visage_' + f]) monde.g.n['visage_' + f].visible = f === (G.t < .9 ? 'touche' : 'attaque'); }
	monde.caisse.root.position.set(caisse.x, 0, caisse.z); monde.coffre.n.couvercle.rotation.x = -1.5 * coffre.o;
	const V = actifs(), quatre = V.length > 1, cols = quatre ? 2 : 1, lig = quatre ? 2 : 1, w = W / cols, h = Hh / lig;
	cam.aspect = w / h; const d = (FILM ? 11.6 : quatre ? 10.4 : 12) * Math.max(1, .82 / cam.aspect), pitch = .64; cam.updateProjectionMatrix();
	const sx = secousse * .09 * Math.sin(temps * 71), sy = secousse * .09 * Math.cos(temps * 57);
	cam.position.set(suivi.x + sx, suivi.y + Math.sin(pitch) * d + sy, suivi.z + Math.cos(pitch) * d); cam.lookAt(suivi.x + sx, suivi.y + sy, suivi.z); if (quatre && !FILM) cam.setViewOffset(w, h, 0, h * .06, w, h); else cam.clearViewOffset();
	const trait = temps - dernierTrait > .008; dernierTrait = temps;
	V.forEach((s, i) => {
		const e = vues[s]; if (!e.pose) return; poser(e.pose);
		vues.forEach((o, k) => o.ruban.m.visible = k === s);
		if (trait && H.n.arme) { const m = H.n.arme, bx = H.boite, a = m.localToWorld(bx.bas.clone()), b = m.localToWorld(bx.haut.clone()); const vit = e.bout && dt > 0 ? e.bout.distanceTo(b) / dt - Math.hypot(J.vx, J.vz, J.vy) : 0; e.bout = b; e.ruban.pas(a, b, HEROS[hero].loin && hero !== 1 || s === 0 ? 0 : clamp((vit - 5) / 14, 0, 1) * (s === 2 ? 1 : .6), HEROS[hero].fx); }
		const x = i % cols * w, y = Hh - (Math.floor(i / cols) + 1) * h, b = quatre ? 1.5 : 0;
		R.setViewport(x, y, w, h); R.setScissor(x + (i % cols ? b : 0), y + (i < 2 ? b : 0), w - b, h - b); R.render(S, cam);
	});
}

// ---- Commandes -----------------------------------------------------------------------------------
function noms() { taille(); $('noms').innerHTML = style === 4 ? STYLES.map((n, i) => `<span style="left:${i % 2 ? 75 : 25}%;${FILM ? 'top:' + (i < 2 ? 1.2 : 51.2) + '%' : (`top:calc(${HAUT}px + (100% - ${HAUT}px) * ${i < 2 ? 0 : .5} + 6px)`)}">${n}</span>`).join('') : ''; }
function appuie() { for (const [i, b] of [...$('styles').children].entries()) b.ariaPressed = i === style; for (const [i, b] of [...$('heros').children].entries()) b.ariaPressed = i === hero; $('mot').textContent = MOTS[style]; $('mot').style.opacity = 1; clearTimeout(appuie.t); appuie.t = setTimeout(() => $('mot').style.opacity = 0, 5000); document.documentElement.style.setProperty('--a', HEROS[hero].c); noms(); }
async function prend(i) {
	const n = await modele(HEROS[i].id); if (H) S.remove(H.root); hero = i; H = n; S.add(H.root);
	if (H.n.arme && !H.boite) { const b = new T.Box3(); H.n.arme.traverse(m => { if (m.geometry) { m.geometry.computeBoundingBox(); b.union(m.geometry.boundingBox); } }); H.boite = { bas: new T.Vector3((b.min.x + b.max.x) / 2, b.max.y * .45, (b.min.z + b.max.z) / 2), haut: new T.Vector3((b.min.x + b.max.x) / 2, b.max.y, (b.min.z + b.max.z) / 2) }; }
	A._reset(i); vues.forEach(v => { v.pose = null; v.bout = null; v.ruban.p = []; }); J.frappe = null; appuie();
}
const main = () => { if ($('demo').dataset.on === '1') { $('demo').dataset.on = '0'; manche.x = manche.z = 0; } };
$('styles').innerHTML = [...STYLES, 'Tous'].map(n => `<button>${n}</button>`).join(''); $('heros').innerHTML = HEROS.map(h => `<button aria-label="${h.nom}">${h.nom.replace('Nécromancien', 'Nécro')}</button>`).join('');
[...$('styles').children].forEach((b, i) => b.onclick = () => { style = i; vues.forEach(v => { v.pose = null; v.ruban.p = []; v.bout = null; }); A._reset(hero); appuie(); });
[...$('heros').children].forEach((b, i) => b.onclick = () => prend(i));
$('demo').onclick = () => { relance(); $('demo').dataset.on = '1'; };
for (const [id, f] of [['saut', sauter], ['attaque', () => attaquer('base')], ['sort', () => attaquer('sort')]]) $(id).onpointerdown = e => { e.preventDefault(); main(); f(); };
{
	let doigt = null, ox, oy; const c = R.domElement, m = $('manche');
	c.onpointerdown = e => { if (doigt !== null) return; doigt = e.pointerId; c.setPointerCapture(doigt); ox = e.clientX; oy = e.clientY; m.hidden = false; m.style.left = ox + 'px'; m.style.top = oy + 'px'; m.firstChild.style.transform = ''; main(); };
	c.onpointermove = e => { if (e.pointerId !== doigt) return; const x = e.clientX - ox, y = e.clientY - oy, d = Math.hypot(x, y) || 1, k = Math.min(d, 48); manche.x = d > 8 ? x / d * k / 48 : 0; manche.z = d > 8 ? y / d * k / 48 : 0; m.firstChild.style.transform = `translate(${x / d * k}px,${y / d * k}px)`; };
	c.onpointerup = c.onpointercancel = e => { if (e.pointerId !== doigt) return; doigt = null; manche.x = manche.z = 0; m.hidden = true; };
	const t = {}, lit = () => { manche.x = (t.ArrowRight || t.KeyD ? 1 : 0) - (t.ArrowLeft || t.KeyA ? 1 : 0); manche.z = (t.ArrowDown || t.KeyS ? 1 : 0) - (t.ArrowUp || t.KeyW ? 1 : 0); };
	addEventListener('keydown', e => { if (e.repeat || e.metaKey || e.ctrlKey) return; const f = { Space: sauter, KeyJ: () => attaquer('base'), KeyK: () => attaquer('sort') }[e.code]; if (f) { e.preventDefault(); main(); f(); } else if (/^Arrow|Key[WASD]/.test(e.code)) { e.preventDefault(); main(); t[e.code] = 1; lit(); } });
	addEventListener('keyup', e => { if (t[e.code]) { t[e.code] = 0; lit(); } }); addEventListener('blur', () => { for (const k in t) t[k] = 0; if (doigt === null && $('demo').dataset.on !== '1') lit(); });
}
function taille() { HAUT = FILM ? 0 : style === 4 ? $('heros').getBoundingClientRect().bottom + 6 : 0; R.setPixelRatio(FILM ? 1 : Math.min(devicePixelRatio, 1.75)); R.setSize(larg(), haut()); } addEventListener('resize', () => { noms(); }); taille();
PAS.forEach(p => { if (p.f === 'attaque') p.f = 'base'; });

try {
	A = await window.ArcAnim();
	const [g, c, k, m, b, t] = await Promise.all(['gobelin', 'coffre', 'caisse', 'mur', 'brasero', 'tonneaux'].map(modele)); monde = { g, coffre: c, caisse: k };
	for (const o of [g, c, k, t, b]) S.add(o.root); c.root.position.set(coffre.x, 0, coffre.z); c.root.rotation.y = -Math.PI / 2; t.root.position.set(-4.7, 0, -3.2); b.root.position.set(6.9, 0, -3.4);
	const feu = new T.PointLight('#ff8a3a', 14, 7); feu.position.set(6.9, 1.6, -3.2); S.add(feu);
	for (let i = -4; i < 6; i++) { const w = m.root.clone(); w.position.set(i * 2 - .1, 0, -4.4); S.add(w); if (i < 1) { const l = m.root.clone(); l.position.set(-6, 0, i * 2 + 4.2); l.rotation.y = Math.PI / 2; S.add(l); } }
	await prend(window.HERO0 || 0); relance(); $('demo').dataset.on = '1'; $('attente').remove();
	if (FILM) { document.body.classList.add('film'); window.avance = avance; window.dessine = dessine; window.prend = async i => { await prend(i); relance(); liste = i ? COURT : PAS; if (i) Object.assign(J, { x: -.9, z: .4, lacet: -1 }); }; window.etat = () => ({ pas, fini: pas >= liste.length, titre: liste.slice(0, pas + 1).reverse().find(p => p.t)?.t || 'Attaques et sort', heros: HEROS[hero].nom, ...J }); window.style4 = i => { style = i; appuie(); }; window.pret = true; }
	else { let av = performance.now(); R.setAnimationLoop(n => { const dt = Math.min(.05, (n - av) / 1000); av = n; if (dt > 0) avance(dt); dessine(dt); }); }
} catch (e) { $('attente').textContent = 'La scène 3D n\'a pas pu s\'ouvrir ici. Essaie dans un autre navigateur.'; console.error(e); }
