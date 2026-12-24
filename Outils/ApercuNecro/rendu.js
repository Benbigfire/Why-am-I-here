// Dessine le nécromancien, ses serviteurs et son livre avec les vrais modèles, sans Unreal. Les effets sont une approximation de ceux du jeu.
//   node rendu.js planche <dossier de three.js> <sortie.png> <p.json>
//   node rendu.js film    <dossier de three.js> <sortie.mp4> <f.json> [image,image...]   avec des numéros : ces images seulement, en .jpg
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [mode, three, out, file, only] = process.argv.slice(2), art = path.join(__dirname, '../../Art');
const html = `<body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await fetch('/f').then(r=>r.json());
const HEROS=['racine','corps','tete','visage','bras_g','bras_d','arme','bouclier','jambe_g','jambe_d'];
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.35; document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.72,normalMap:nm,normalScale:new T.Vector2(.9,.9)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.45;')};
const S=new T.Scene(); S.background=new T.Color('#0a1216'); const L=new GLTFLoader(), files={}, models={};
async function model(n,id){ const key=n+'#'+id; if(models[key])return models[key]; files[n]??=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene; const g=files[n].clone(true),P=[];
  g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(),walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false} S.add(root); return models[key]={root,P}; }
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])});
const I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f,names){ const R=delta(f.p[0]); m.root.position.set(-f.y*.01,(f.z||0)*.01,f.x*.01); m.root.rotation.y=-f.w*Math.PI/180; m.root.scale.setScalar(f.k||1);
  for(const e of m.P){ let i=names.indexOf(e.name); if(i<0&&e.name.startsWith('visage_'))i=names.indexOf('visage'); const d=i>=0?delta(f.p[i]):I,p=e.par||R;
    e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); else if(f.nobook&&(e.name==='arme'||e.name==='bouclier'))e.o.visible=false; else e.o.visible=true; e.o.matrix.compose(e.t,e.q,e.s); } }
const fl=new T.Mesh(new T.PlaneGeometry(80,80),new T.MeshStandardMaterial({color:'#38423f',roughness:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true; {const uv=fl.geometry.attributes.uv; for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*40,uv.getY(i)*40);} S.add(fl);
const a=new T.DirectionalLight('#ffd0a0',2.6); a.position.set(-3,7,-3); a.castShadow=true; a.shadow.mapSize.set(2048,2048); Object.assign(a.shadow.camera,{left:-13,right:13,top:13,bottom:-13,far:40}); a.shadow.bias=-.002; a.shadow.normalBias=.03; S.add(a);
const b=new T.DirectionalLight('#5ae0a0',1.5); b.position.set(4,4,4); S.add(b,new T.HemisphereLight('#8fb6b0','#2a2018',1.4));
const cam=new T.PerspectiveCamera(28,1,.1,200);
// le livre détaché : même calcul que UArcNecro::PoseBook, dans le repère de three (avant = z, droite = -x, haut = y)
const V=(x,y,z)=>new T.Vector3(-y,z,x), spine=new T.Vector3(0,.342,.9397), pages=new T.Vector3(0,.9397,-.342), books=[];
const basis=(s,n)=>{const x=new T.Vector3().crossVectors(n,s);return new T.Quaternion().setFromRotationMatrix(new T.Matrix4().makeBasis(x,n,s))};
async function book(i){ if(books[i])return books[i]; const m=await model('necromancien','livre'+i),g=new T.Group(); m.root.visible=false; const h=['arme','bouclier'].map(n=>{const o=m.P.find(e=>e.name===n).o; o.matrixAutoUpdate=true; o.visible=true; g.add(o); return o}); S.add(g); return books[i]={g,h}; }
async function placeBook(i,B){ const k=await book(i); k.g.visible=true; const q=basis(V(...B.s).normalize(),V(...B.n).normalize()).multiply(basis(spine,pages).invert()),A=76*B.c*Math.PI/180;
  k.h.forEach((o,j)=>{o.position.set(-B.y*.01,B.z*.01,B.x*.01); o.quaternion.copy(q).multiply(new T.Quaternion().setFromAxisAngle(spine,j?A:-A)); o.scale.setScalar(B.k);}); }
const ball=new T.IcosahedronGeometry(.5,2), ink=new T.MeshStandardMaterial({color:'#0a0d0b',roughness:.35}), soul=new T.MeshStandardMaterial({color:'#2bff70',emissive:'#22e060',emissiveIntensity:1.6}), blood=new T.MeshStandardMaterial({color:'#8a0408',roughness:.3,emissive:'#400204'});
const mats=[ink,soul,blood], balls=[]; const rings=[];
window.size=(w,h)=>r.setSize(w,h); window.count=()=>D.frames.length;
const W=250;
window.sheet=async()=>{ size(W*6,W*4); const m=await model('necromancien',0); for(let n=0;n<D.length;n++){ const f=D[n]; pose(m,{...f,x:0,y:0,w:0,nobook:f.n==='vol'},HEROS);
   for(const k of books)k.g.visible=false; if(f.n==='vol')await placeBook(0,{x:0,y:0,z:-14,s:[1,0,-.12],n:[.12,0,1],c:.2,k:1.7});
   draw((n%6)*W,(n/6|0)*2*W,W,W,.95,Math.PI-.7,6.4,0,.8); draw((n%6)*W,(n/6|0)*2*W+W,W,W,.2,.9,6.4,0,.8);} };
function draw(x,y,w,h,el,az,dist,z,up=.9,cx=0){ cam.position.set(cx+Math.sin(az)*Math.cos(el)*dist,up+Math.sin(el)*dist,z+Math.cos(az)*Math.cos(el)*dist); cam.lookAt(cx,up,z); cam.aspect=w/h; cam.updateProjectionMatrix(); const H=r.domElement.height; r.setViewport(x,H-y-h,w,h); r.setScissor(x,H-y-h,w,h); r.setScissorTest(true); r.render(S,cam); }
window.film=async i=>{ const f=D.frames[i]; for(const k in models)models[k].root.visible=false; for(const k of books)if(k)k.g.visible=false;
  for(const x of f.a){const m=await model(x.m,x.i); m.root.visible=true; pose(m,x,x.m==='necromancien'?HEROS:D.noms);}
  for(let k=0;k<f.b.length;k++)await placeBook(k,f.b[k]);
  f.o.forEach((o,k)=>{const m=balls[k]??=(()=>{const m=new T.Mesh(ball);m.castShadow=true;S.add(m);return m})(); m.visible=true; m.material=mats[o[4]]; m.position.set(-o[1]*.01,o[2]*.01,o[0]*.01); m.scale.set(o[3],o[5]??o[3],o[3]);}); for(let k=f.o.length;k<balls.length;k++)balls[k].visible=false;
  // la caméra du jeu : elle plonge de 56 degrés et regarde vers +X
  draw(0,0,1280,720,.977,Math.PI,f.c[2],f.c[0]*.01,.4,-f.c[1]*.01); };
window.grab=(q,t)=>r.domElement.toDataURL(t||'image/jpeg',q); window.ready=1;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = q.url.split('?')[0]; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = u === '/f' ? file : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage();
  p.on('pageerror', e => console.error(e)); await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const shot = async (t) => Buffer.from((await p.evaluate(t => grab(.92, t), t)).split(',')[1], 'base64');
  if (mode === 'planche') { await p.evaluate('sheet()'); fs.writeFileSync(out, await shot('image/png')); }
  else {
    await p.evaluate('size(1280,720)');
    if (only) for (const i of only.split(',')) { await p.evaluate(i => film(i).then(() => 0), +i); fs.writeFileSync(out.replace(/\.\w+$/, '-' + i + '.jpg'), await shot()); }
    else {
      const F = JSON.parse(fs.readFileSync(file)), Font = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf';
      const V = F.titres.map(t => `drawtext=fontfile=${Font}:text='${t.t.replace(/'/g, '’').replace(/:/g, '\\:')}':x=(w-tw)/2:y=h-74:fontsize=34:fontcolor=white:borderw=4:bordercolor=black@0.7:enable='between(t,${t.a},${t.z - .02})'`);
      const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-vf', V.join(','), '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
      for (let i = 0, n = F.frames.length; i < n; i++) { await p.evaluate(i => film(i).then(() => 0), i); if (!ff.stdin.write(await shot())) await new Promise(z => ff.stdin.once('drain', z)); }
      ff.stdin.end(); await new Promise(z => ff.on('close', z));
    }
  }
  await b.close(); srv.close();
});
