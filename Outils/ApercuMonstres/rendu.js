// Rend poses.json avec les vrais modèles .glb (Three.js dans Chromium) : planches d'images ou vidéo.
// Usage : node rendu.js planche <poses.json> <Art/> <three/> <sortie/> [scène...]   (une image toutes les 0,2 s)
//         node rendu.js video   <poses.json> <Art/> <three/> <sortie.mp4>
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path');
const { spawn } = require('child_process');
const [mode, posesPath, art, three, out, ...only] = process.argv.slice(2);
const page_html = `<body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script>
<script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await (await fetch('/poses.json')).json(), names=D._noms;
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.25;
document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.72,normalMap:nm,normalScale:new T.Vector2(.9,.9)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.45;')};
const L=new GLTFLoader(), models={};
async function model(n){ if(models[n])return models[n]; const g=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene; const P=[];
  g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(); g.updateMatrixWorld();
  const walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false}
  return models[n]={root,P}; }
const V=new T.Vector3();
function delta(a){return{t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])}}
function pose(m,f,lift){ const R=delta(f.p[0]); R.t.y+=lift; // composition des transformations comme dans Unreal
  for(const e of m.P){ const i=names.indexOf(e.name), d=i>=0?delta(f.p[i]):{t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
    const p=e.par||R; e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===f.f;
    e.o.matrix.compose(e.t,e.q,e.s); } }
const VIEW={gobelin:2.8,squelette:3.1,armure:3.7,follet:2.6,mutant:3,anguille:3.3,ogre:6,tentacule:8.5,pieuvre:7,dragon:14,micacael:5.6,micacael_volant:6.4,cavalier:6.6,chevalier:4,cri:3.9,peintre_copie:4.4,peintre:3.4,maitre_forge:6.4,maitre_forge_feu:7,danseuse_morte:2.3,danseur_mort:2.5,bandit_revolver:3.2,bandit_fusil:3.3,bandit_dynamite:3.2,bandit_revolver_selle:3.2,bandit_fusil_selle:3.3,bandit_dynamite_selle:3.2};
const scenes={};
async function scene(k,back){ const key=k+back; if(scenes[key])return scenes[key]; const S=new T.Scene(); S.background=new T.Color('#0a1a22'); const v=VIEW[k]||4.6, m=await model(D[k].model);
  const holder=new T.Group(); holder.add(m.root); holder.rotation.y=(back?0:-.55); S.add(holder);
  const fl=new T.Mesh(new T.PlaneGeometry(80,80),new T.MeshStandardMaterial({color:k==='pieuvre'||k==='tentacule'?'#0f5a60':'#39454a',roughness:k==='pieuvre'?.3:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true;
  const uv=fl.geometry.attributes.uv; for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*40,uv.getY(i)*40); S.add(fl);
  const a=new T.DirectionalLight('#ffd0a0',2.6); a.position.set(-v,v*1.6,v*1.2); a.castShadow=true; a.shadow.mapSize.set(1024,1024); const c=a.shadow.camera; c.left=c.bottom=-v*1.2;c.right=c.top=v*1.2;c.far=v*6; a.shadow.bias=-.002; a.shadow.normalBias=.03; S.add(a);
  const b=new T.DirectionalLight('#5aa0e0',2.2); b.position.set(v,v,-v); S.add(b); S.add(new T.HemisphereLight('#7fa6c0','#2a2018',1.1));
  const cam=new T.PerspectiveCamera(28,1,.1,200); const el=.8, dist=v*2.05; cam.position.set(0,Math.sin(el)*dist+v*.28,Math.cos(el)*dist); cam.lookAt(0,v*(k==='dragon'?.27:.31),0);
  return scenes[key]={S,cam,m}; }
window.info=()=>Object.fromEntries(Object.entries(D).filter(([k])=>k[0]!=='_').map(([k,s])=>[k,s.frames.length]));
window.size=(w,h)=>{r.setSize(w,h);};
window.draw=async(k,i,x,y,w,h)=>{const s=await scene(k,false); const f=D[k].frames[Math.min(i,D[k].frames.length-1)];
  pose(s.m,f,f.h*.01); s.cam.aspect=w/h; s.cam.updateProjectionMatrix(); const H=r.domElement.height; r.setViewport(x,H-y-h,w,h); r.setScissor(x,H-y-h,w,h); r.setScissorTest(true); r.render(s.S,s.cam);};
window.grab=q=>r.domElement.toDataURL('image/jpeg',q);
window.ready=1;
</script></body>`;
// Légendes : [début, fin, texte, x, y] en secondes
function legendes(info) {
  const m = info.gobelin / 30, p = m + info.pieuvre / 30, L = [];
  const acts = (t0, end, a) => a.forEach(([t, n], i) => L.push([t0 + t, t0 + (a[i + 1] ? a[i + 1][0] : end), n, '(w-tw)/2', 'h-46', 26]));
  ['Gobelin', 'Squelette', 'Armure', 'Follet', 'Mutant', 'Anguillard', 'Ogre', 'Tentacule'].forEach((n, i) => L.push([0, m, n, 14 + (i % 4) * 320, 12 + (i >> 2) * 360, 20]));
  acts(0, m, [[0, 'Au repos'], [2.4, 'Marche'], [4.6, 'Attaque'], [6.9, 'Touché'], [7.9, 'En feu'], [8.8, 'Mort']]);
  acts(m, p - m, [[0, 'La Matriarche guette'], [1.6, 'Elle fait surface'], [4, 'Invoque un tentacule'], [6.4, 'Crache'], [7.6, 'Lâche son encre'], [9.6, 'Touchée'], [11.4, 'Mort']]);
  acts(p, info.dragon / 30, [[0, 'Vorgath en vol'], [1.6, 'Souffle du ciel'], [4.2, 'Plongeon'], [7, 'Morsure'], [9, 'Coup de queue'], [11.4, 'Souffle au sol'], [13.8, 'Touché'], [14.8, 'Envol'], [16.4, 'Mort']]);
  const police = process.env.POLICE || '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf';
  return L.map(([a, b, t, x, y, s]) => `drawtext=fontfile=${police}:text='${t}':x=${x}:y=${y}:fontsize=${s}:fontcolor=white:borderw=3:bordercolor=black@0.7:enable='between(t,${a.toFixed(2)},${(b - 0.02).toFixed(2)})'`).join(',');
}
const srv = http.createServer((q, s) => {
  const u = decodeURIComponent(q.url.split('?')[0]);
  if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(page_html); }
  const f = u === '/poses.json' ? posesPath : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage(); p.on('console', m => m.type() === 'error' && console.error(m.text())); p.on('pageerror', e => console.error(e));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const info = await p.evaluate('info()');
  const shot = async () => Buffer.from((await p.evaluate('grab(.9)')).split(',')[1], 'base64');
  if (mode === 'planche') {
    const step = +(process.env.PAS || 6), debut = +(process.env.DEBUT || 0), fin = +(process.env.FIN || 1e9);
    for (const k of Object.keys(info)) {
      if (only.length && !only.includes(k)) continue;
      const fr = []; for (let i = debut; i < Math.min(info[k], fin); i += step) fr.push(i);
      const C = 11, w = 170, h = 170; await p.evaluate(([a, c]) => size(a, c), [C * w, Math.ceil(fr.length / C) * h]);
      await p.evaluate(async ([k, fr, C, w, h]) => { for (let n = 0; n < fr.length; n++) await draw(k, fr[n], (n % C) * w, Math.floor(n / C) * h, w, h); }, [k, fr, C, w, h]);
      fs.writeFileSync(path.join(out, k + '.jpg'), await shot()); console.log(k, fr.length);
    }
  } else {
    // vidéo : d'abord les sept monstres et le tentacule en mosaïque, puis chaque boss en grand
    const W = 1280, H = 720; await p.evaluate(([a, c]) => size(a, c), [W, H]);
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-vf', legendes(info), '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '21', '-preset', 'fast', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    const small = ['gobelin', 'squelette', 'armure', 'follet', 'mutant', 'anguille', 'ogre', 'tentacule'];
    const send = async () => { const j = await shot(); if (!ff.stdin.write(j)) await new Promise(z => ff.stdin.once('drain', z)); };
    for (let i = 0; i < info.gobelin; i++) { await p.evaluate(async ([s, i]) => { for (let n = 0; n < 8; n++) await draw(s[n], i, (n % 4) * 320, (n >> 2) * 360, 320, 360); }, [small, i]); await send(); }
    for (const k of ['pieuvre', 'dragon']) for (let i = 0; i < info[k]; i++) { await p.evaluate(([k, i]) => draw(k, i, 0, 0, 1280, 720), [k, i]); await send(); }
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
