// Film de l'aperçu : node film.js /tmp/choc.json ../../Art <dossier de three.js> sortie.mp4 [images,séparées,par,virgules -> planche .jpg]
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path');
const { spawn } = require('child_process');
const [posesPath, art, three, out, stills] = process.argv.slice(2);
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
async function model(n){ const g=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene; const P=[];
  g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(); g.updateMatrixWorld();
  const walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false}
  return {root,P}; }
const V=new T.Vector3();
function delta(a){return{t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])}}
function pose(m,f,lift){ const R=delta(f.p[0]); R.t.y+=lift; // composition des transformations comme dans Unreal
  for(const e of m.P){ const i=names.indexOf(e.name), d=i>=0?delta(f.p[i]):{t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
    const p=e.par||R; e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===f.f;
    e.o.matrix.compose(e.t,e.q,e.s); } }
const S=new T.Scene(); S.background=new T.Color('#0a1a22');
const bodies=[]; for(const c of D.corps){const m=await model(c.model); const h=new T.Group(); h.add(m.root); S.add(h); bodies.push({m,h,c});}
const pav=(w,h)=>{const g=new T.PlaneGeometry(w,h),uv=g.attributes.uv;for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*w/2,uv.getY(i)*h/2);return g};
const fl=new T.Mesh(pav(40,40),new T.MeshStandardMaterial({color:'#39454a',roughness:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true; S.add(fl);
const wall=new T.Mesh(new T.BoxGeometry(40,2.6,.6),new T.MeshStandardMaterial({color:'#4c4a52',roughness:.95,normalMap:nm})); wall.position.set(0,1.3,D.mur*.01-.3); wall.castShadow=wall.receiveShadow=true; S.add(wall);
const a=new T.DirectionalLight('#ffd0a0',2.6); a.position.set(-5,9,6); a.castShadow=true; a.shadow.mapSize.set(2048,2048); const c=a.shadow.camera; c.left=c.bottom=-9;c.right=c.top=9;c.far=30; a.shadow.normalBias=.03; S.add(a);
const b=new T.DirectionalLight('#5aa0e0',1.6); b.position.set(5,5,-5); S.add(b); S.add(new T.HemisphereLight('#7fa6c0','#2a2018',1.1));
const boom=new T.Mesh(new T.IcosahedronGeometry(1,2),new T.MeshStandardMaterial({color:'#ff8a30',emissive:'#ff5a10',emissiveIntensity:.45,roughness:.8,normalMap:nm})); S.add(boom);
const cam=new T.PerspectiveCamera(30,16/9,.1,200); cam.position.set(.4,11.6,11.4); cam.lookAt(.4,.5,-1.2);
// Unreal : +X avant, +Y droite. Ici, les corps regardent la caméra (+z), leur droite est à gauche de l'image.
window.info=()=>D.corps[0].frames.length; window.size=(w,h)=>r.setSize(w,h);
window.draw=i=>{ for(const {m,h,c} of bodies){const f=c.frames[i]; h.position.set(-f.y*.01+1.4,0,f.x*.01); pose(m,f,f.h*.01);}
  const t=i/30-D.boum[0]; boom.visible=t>=0&&t<.35; if(boom.visible){const k=Math.sin(Math.PI*Math.min(1,t/.35)); boom.scale.setScalar(.2+1.5*k);} boom.position.set(-D.boum[2]*.01+1.4,.4,D.boum[1]*.01);
  r.render(S,cam); };
window.grab=q=>r.domElement.toDataURL('image/jpeg',q); window.ready=1;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = decodeURIComponent(q.url.split('?')[0]);
  if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(page_html); }
  const f = u === '/poses.json' ? posesPath : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage(); p.on('pageerror', e => console.error(e));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const N = await p.evaluate('info()'), shot = async () => Buffer.from((await p.evaluate('grab(.9)')).split(',')[1], 'base64');
  await p.evaluate(stills ? 'size(640,360)' : 'size(1280,720)');
  if (stills) for (const i of stills.split(',')) { await p.evaluate(i => draw(i), +i); fs.writeFileSync(out + '_' + i.padStart(3, '0') + '.jpg', await shot()); }
  else {
    const font = process.env.POLICE || '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf';
    const say = (t, a, z) => `drawtext=fontfile=${font}:text='${t}':x=(w-tw)/2:y=h-58:fontsize=30:fontcolor=white:borderw=3:bordercolor=black@0.7:enable='between(t,${a},${z})'`;
    const vf = [say('Ils arment leur coup', 0.6, 1.44), say('Un coup reçu arrête leur geste', 1.45, 3.35), say('Explosion \\: projetés contre le mur', 3.4, 5.2), say('Les vivants se relèvent', 5.25, 7.2)].join(',');
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-vf', vf, '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-preset', 'fast', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = 0; i < N; i++) { await p.evaluate(i => draw(i), i); const j = await shot(); if (!ff.stdin.write(j)) await new Promise(z => ff.stdin.once('drain', z)); }
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
