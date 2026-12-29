// Rend convoi.json (voir convoi.cpp) avec les vrais modèles .glb. Usage : node convoi.js <convoi.json> <Art/> <three/> <sortie.jpg> <secondes,...> [colonnes] [camera : x,y,z,visée x,y,z en m ou « suit »]
const { chromium } = require('playwright'); const http = require('http'), fs = require('fs'), path = require('path');
const [poses, art, three, out, times, cols = '3', view = 'jeu', size = '640x400'] = process.argv.slice(2); const [W, H] = size.split('x').map(Number);
const html = `<body style="margin:0"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await (await fetch('/poses.json')).json(); const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.15; document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.75,normalMap:nm,normalScale:new T.Vector2(.8,.8)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.35;')};
const S=new T.Scene(); S.background=new T.Color('#d99a63'); S.fog=new T.Fog('#d99a63',30,75);
const sand=new T.Mesh(new T.PlaneGeometry(200,200),new T.MeshStandardMaterial({color:'#b5713f',roughness:1})); sand.rotation.x=-Math.PI/2; sand.position.y=-1.89; sand.receiveShadow=true; S.add(sand);
const a=new T.DirectionalLight('#ffd9a8',3.2); a.position.set(9,16,-9); a.castShadow=true; a.shadow.mapSize.set(2048,2048); Object.assign(a.shadow.camera,{left:-16,right:16,top:16,bottom:-16,far:60}); a.shadow.bias=-.002; a.shadow.normalBias=.04; S.add(a); S.add(new T.HemisphereLight('#a8c4e0','#8a5a38',1.5));
const L=new GLTFLoader(), pool={};
async function load(id,n){const key=id+n; if(pool[key])return pool[key]; const g=(await L.loadAsync('/art/'+n+'.glb')).scene, P=[]; g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}}); const root=new T.Group();
 const walk=(o,par)=>{const e={o,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)}; for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false} S.add(root); return pool[key]={root,P};}
const id=[0,0,0,0,0,0,1,1,1,1], delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])});
function place(m,A){m.root.visible=true; m.root.position.set(-A.at[1]*.01,A.at[2]*.01,A.at[0]*.01); m.root.rotation.y=-A.at[3]*Math.PI/180; const R=delta(A.p._racine||id);
 for(const e of m.P){const d=delta(A.p[e.o.name]||id),p=e.par||R; e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t); if(e.o.name.startsWith('visage_'))e.o.visible=e.o.name===A.f; e.o.matrix.compose(e.t,e.q,e.s);}}
for(const [n,y] of D.haut?[['train_voiture_fermee',0],['train_wagon_plat',-1100],['train_wagon_plat',1100]]:[['train_wagon_plat',0],['train_wagon_foin',1000],['train_wagon_plat',-1000]]){const m=await load('w'+y,'decor/'+n); place(m,{at:[0,y,-169,90],p:{},f:''}); m.root.scale.setScalar(1.3); m.fixe=1;}
const cam=new T.PerspectiveCamera(38,${W}/${H},.1,200);
window.size=(w,h)=>r.setSize(w,h);
window.draw=async(i,x,y)=>{const F=D.frames[Math.min(i,D.frames.length-1)]; for(const k in pool)if(!pool[k].fixe)pool[k].root.visible=false; for(const A of F)place(await load(A.id,A.m),A);
 const v='${view}'.split(',').map(Number); if(v.length===6){cam.position.set(-v[1],v[2],v[0]);cam.lookAt(-v[4],v[5],v[3]);} else {cam.position.set(0,9.5,-19);cam.lookAt(0,.3,-3.5);}
 r.setViewport(x,r.domElement.height-y-${H},${W},${H}); r.setScissor(x,r.domElement.height-y-${H},${W},${H}); r.setScissorTest(true); r.render(S,cam);};
window.ready=1;
</script>`;
const srv = http.createServer((q, s) => { const u = q.url; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); } const f = u === '/poses.json' ? poses : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7)); if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); } s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : 'application/octet-stream'); fs.createReadStream(f).pipe(s); }).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage(); p.on('console', m => m.type() === 'error' && console.error(m.text())); p.on('pageerror', e => console.error(e));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const t = times.split(',').map(Number), C = +cols; await p.evaluate(([w, h]) => size(w, h), [C * W, Math.ceil(t.length / C) * H]);
  for (let n = 0; n < t.length; n++) await p.evaluate(([i, x, y]) => draw(i, x, y), [Math.round(t[n] * 15), (n % C) * W, Math.floor(n / C) * H]);
  fs.writeFileSync(out, Buffer.from((await p.evaluate("document.querySelector('canvas').toDataURL('image/jpeg',.92)")).split(',')[1], 'base64')); await b.close(); srv.close();
});
