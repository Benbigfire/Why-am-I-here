// Dessine poses.json avec les vrais modèles : planche de poses (deux vues) ou film. Les effets sont une approximation de ceux du jeu.
//   node rendu.js planche <dossier de three.js> <sortie.jpg> <poses.json...>      une ligne par fichier
//   node rendu.js film    <dossier de three.js> <sortie.mp4> <film.json>
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [mode, three, out, ...files] = process.argv.slice(2), art = path.join(__dirname, '../../Art');
const html = `<body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await Promise.all([...Array(${files.length}).keys()].map(i=>fetch('/f'+i).then(r=>r.json())));
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.25; document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.72,normalMap:nm,normalScale:new T.Vector2(.9,.9)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.45;')};
const S=new T.Scene(); S.background=new T.Color('#0a1a22'); const L=new GLTFLoader(), models={};
async function model(n){ if(models[n])return models[n]; const g=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene,P=[]; g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(),walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false} S.add(root); return models[n]={root,P}; }
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])});
const I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f,names){ const R=delta(f.p[0]); m.root.position.set(-f.y*.01,0,f.x*.01); m.root.rotation.y=-f.w*Math.PI/180;
  for(const e of m.P){ let i=names.indexOf(e.name); if(i<0&&e.name.startsWith('visage_'))i=names.indexOf('visage'); const d=i>=0?delta(f.p[i]):I,p=e.par||R;
    e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); if(f.h&&!e.name.startsWith('visage_'))e.o.visible=!f.h.includes(e.name); e.o.matrix.compose(e.t,e.q,e.s); } }
const fl=new T.Mesh(new T.PlaneGeometry(80,80),new T.MeshStandardMaterial({color:'#39454a',roughness:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true; {const uv=fl.geometry.attributes.uv; for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*40,uv.getY(i)*40);} S.add(fl);
const a=new T.DirectionalLight('#ffd0a0',2.6); a.position.set(-3,7,3); a.castShadow=true; a.shadow.mapSize.set(2048,2048); Object.assign(a.shadow.camera,{left:-9,right:9,top:9,bottom:-9,far:30}); a.shadow.bias=-.002; a.shadow.normalBias=.03; S.add(a);
const b=new T.DirectionalLight('#5aa0e0',2.2); b.position.set(4,4,-4); S.add(b,new T.HemisphereLight('#7fa6c0','#2a2018',1.1));
const cam=new T.PerspectiveCamera(28,1,.1,200), basic=(c,o=1)=>new T.MeshBasicMaterial({color:c,transparent:true,opacity:o});
const ring=new T.Mesh(new T.TorusGeometry(1,.07,10,60),basic('#ffcc55')); ring.rotation.x=Math.PI/2; const bits=[...Array(16)].map((_,i)=>{const m=new T.Mesh(new T.IcosahedronGeometry(.09,0),basic('#ffe2a8'));m.a=i*2.4;m.u=.5+((i*7)%5)/5;return m});
const arrow=new T.Group(); {const c=new T.Mesh(new T.CylinderGeometry(.035,.035,1.3),new T.MeshStandardMaterial({color:'#8a5a30'})),h=new T.Mesh(new T.ConeGeometry(.1,.3),new T.MeshStandardMaterial({color:'#aab'}));c.rotation.x=h.rotation.x=Math.PI/2;h.position.z=.75;arrow.add(c,h);} S.add(ring,...bits,arrow);
let fx={k:'',t:9,z:0};
window.size=(w,h)=>r.setSize(w,h); window.count=()=>D[0].frames.length;
async function show(d,i,n){ const f=d.frames[i]; for(const k in models)models[k].root.visible=false;
  for(const x of f.a){const m=await model(x.m); m.root.visible=true; pose(m,x,x.p.length===d.heros.length?d.heros:d.noms);}
  if(f.fx)fx={k:f.fx,t:0,z:f.fx==='mort'?6.2:f.fx==='taille'?1.5:.95}; else fx.t+=1/30;
  const u=fx.t/(fx.k==='pare'?.38:.24), on=u<1&&f.s!==undefined; ring.visible=on&&fx.k==='pare'; ring.position.set(0,.06,0); ring.scale.setScalar(.4+2.1*Math.sqrt(u)); ring.material.opacity=1-u;
  bits.forEach((m,j)=>{ m.visible=on&&j<(fx.k==='pare'?16:7); m.material.color.set(fx.k==='bloque'?'#b8c4d8':'#ffd98a'); const q=(fx.k==='pare'?1.6:.7)*m.u*Math.sqrt(u); m.position.set(Math.cos(m.a)*q,1.05+Math.sin(m.a)*q*.7,fx.z+.2*q); m.scale.setScalar((1-u)*(fx.k==='pare'?1.6:1)); m.rotation.set(m.a,m.a,0); });
  arrow.visible=!!f.fl&&f.fl[0]>0; if(arrow.visible){arrow.position.set(0,1,f.fl[0]*.01);arrow.rotation.y=f.fl[1]>0?0:Math.PI;} return f; }
function draw(x,y,w,h,el,az,dist,z){ cam.position.set(Math.sin(az)*Math.cos(el)*dist,.9+Math.sin(el)*dist,z+Math.cos(az)*Math.cos(el)*dist); cam.lookAt(0,.9,z); cam.aspect=w/h; cam.updateProjectionMatrix(); const H=r.domElement.height; r.setViewport(x,H-y-h,w,h); r.setScissor(x,H-y-h,w,h); r.setScissorTest(true); r.render(S,cam); }
window.sheet=async()=>{ const w=230; size(w*8,w*D.length); for(let n=0;n<D.length;n++)for(let k=0;k<4;k++){ await show(D[n],k); draw(k*2*w,n*w,w,w,.98,.9,6,0); draw((k*2+1)*w,n*w,w,w,.25,.5,6,0);} };
window.film=async i=>{ const f=await show(D[0],i); const bow=f.s===2; draw(0,0,1280,720,.86,-1.25,bow?15:8.6,bow?3:.8); return f; };
window.grab=q=>r.domElement.toDataURL('image/jpeg',q); window.ready=1;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = q.url.split('?')[0]; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = /^\/f\d+$/.test(u) ? files[+u.slice(2)] : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage();
  p.on('pageerror', e => console.error(e)); await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const shot = async () => Buffer.from((await p.evaluate('grab(.92)')).split(',')[1], 'base64');
  if (mode === 'planche') { await p.evaluate('sheet()'); fs.writeFileSync(out, await shot()); }
  else {
    await p.evaluate('size(1280,720)'); const n = await p.evaluate('count()'), Font = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', L = 4.4;
    const say = (t, a, z, x, y, s, c = 'white') => `drawtext=fontfile=${Font}:text='${t}':x=${x}:y=${y}:fontsize=${s}:fontcolor=${c}:borderw=4:bordercolor=black@0.7:enable='between(t,${a.toFixed(2)},${(z - .02).toFixed(2)})'`;
    const V = [], T = ['Tenir L2 \\: le bouclier arrête les coups, contre de la rage', 'Appuyer juste avant le coup \\: parade, l’ennemi est sonné', 'Une flèche parée repart chez son tireur'];
    T.forEach((t, i) => V.push(say(t, i * L, (i + 1) * L, '(w-tw)/2', 'h-70', 30)));
    const F = JSON.parse(fs.readFileSync(files[0])).frames; let k0 = -1;
    F.forEach((f, i) => { if (f.k && k0 < 0) k0 = i; if (k0 >= 0 && (!f.k || i === F.length - 1)) { V.push(say('L2', k0 / 30, i / 30, 60, 50, 54, '#ffd35a')); k0 = -1; } if (f.fx === 'pare') V.push(say(f.s === 2 ? 'Renvoyé !' : 'Parade !', i / 30, i / 30 + .8, '(w-tw)/2', 90, 60, '#ffd35a')); });
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-vf', V.join(','), '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = 0; i < n; i++) { await p.evaluate(i => film(i).then(() => 0), i); if (!ff.stdin.write(await shot())) await new Promise(z => ff.stdin.once('drain', z)); }
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
