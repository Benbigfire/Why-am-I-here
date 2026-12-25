// Dessine film.json avec les vrais modèles de Art/. Les lumières sont approximatives, le reste vient du code du jeu.
//   node rendu.js <dossier de three.js> <film.json> image <sortie> 30,120,400        images fixes (sortie-30.jpg...)
//   node rendu.js <dossier de three.js> <film.json> film <sortie.mp4> [début fin]     en images
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [three, film, mode, out, a1, a2] = process.argv.slice(2), art = path.join(__dirname, '../../Art');
const html = `<meta charset=utf-8><body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await fetch('/film').then(r=>r.json()), W=1280, H=720;
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.setSize(W,H); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.25;
const S=new T.Scene(); S.background=new T.Color('#0a1020'); const L=new GLTFLoader();
const P=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100), up=new T.Vector3(0,1,0), rad=Math.PI/180, Q=a=>new T.Quaternion().setFromAxisAngle(up,a), M4=T.Matrix4;
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
function clay(tint,glow){ const m=new T.MeshStandardMaterial({vertexColors:true,roughness:.75,normalMap:nm,normalScale:new T.Vector2(.85,.85)}); m.color.setRGB(...tint);
  m.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*'+glow.toFixed(2)+';')}; m.customProgramCacheKey=()=>'c'+glow; return m; }
const files={}, load=async f=>files[f]??=(await L.loadAsync('/art/'+f+'.glb')).scene;
// décor
const ARG=[.9,.97,1.15], MAT=[[1,1,1],ARG.map(a=>a*1.6),[1.2,1.2,1.1],ARG,[1.5,1.8,2.5],ARG.map(a=>a*1.09)].map(t=>clay(t,.75));
const groups={}; for(const i of D.items)(groups[i[0]+'#'+i[8]]??=[]).push(i);
for(const k in groups){ const g=groups[k], sc=await load((g[0][0]==='nuage'?'effets/':'decor/')+g[0][0]); sc.updateMatrixWorld(true);
  sc.traverse(o=>{ if(!o.isMesh)return; const m=new T.InstancedMesh(o.geometry,MAT[g[0][8]],g.length); g.forEach((i,n)=>m.setMatrixAt(n,new M4().compose(P(i[1],i[2],i[3]),Q((180-i[4])*rad),new T.Vector3(i[5],i[7],i[6])).multiply(o.matrixWorld))); m.receiveShadow=true; m.castShadow=!/^(dalle|sol|pave)/.test(g[0][0]); m.frustumCulled=false; S.add(m); }); }
const Mid=P(D.images[0].c[0],D.images[0].c[1],D.sol);
{ const f=new T.Mesh(new T.PlaneGeometry(90,90),new T.MeshStandardMaterial({color:'#0a0b0e',roughness:1})); f.rotation.x=-Math.PI/2; f.position.copy(Mid); f.position.y-=.35; S.add(f); }
const sun=new T.DirectionalLight('#dfe6ff',2.6); sun.position.copy(Mid).add(new T.Vector3(-8,18,7)); sun.target.position.copy(Mid); sun.castShadow=true; sun.shadow.mapSize.set(2048,2048); Object.assign(sun.shadow.camera,{left:-20,right:20,top:18,bottom:-18,far:60}); sun.shadow.bias=-.002; sun.shadow.normalBias=.03;
const rim=new T.DirectionalLight('#7fa8ff',1.1); rim.position.copy(Mid).add(new T.Vector3(8,8,-12)); rim.target.position.copy(Mid); S.add(sun,sun.target,rim,rim.target,new T.HemisphereLight('#8fa4c8','#2a2018',1.2));
for(const f of D.feux.slice(0,4)){ const l=new T.PointLight('#ff8a3c',22,7); l.position.copy(P(f[0],f[1],D.sol+170)); S.add(l); }
// personnages : composition des morceaux comme dans Unreal
const nets=[]; async function actor(n){ const g=(await load('personnages/'+n)).clone(true), m=clay([1,1,1],.45), list=[]; m.emissive=new T.Color(0,0,0); g.traverse(o=>{if(o.isMesh){o.material=m;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(), walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};list.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of list){root.add(e.o);e.o.matrixAutoUpdate=false;e.o.frustumCulled=false} S.add(root); return {root,P:list,m}; }
const cast=[]; for(const a of D.images[0].a)cast.push(await actor(a.m));
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])}), I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f,names){ const R=delta(f.p[0]); m.root.position.copy(P(f.x,f.y,f.z)); m.root.rotation.y=Math.PI-f.w*rad; m.m.emissive.setRGB(f.h?.5:0,0,0);
  for(const e of m.P){ let i=names.indexOf(e.name); if(i<0&&e.name.startsWith('visage_'))i=names.indexOf('visage'); const d=i>=0?delta(f.p[i]):I,p=e.par||R;
    e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); e.o.matrix.compose(e.t,e.q,e.s); } }
// pièces des effets
const pool=async(f,color,glow,n,flat)=>{ const s=await load('effets/'+f); let geo; s.traverse(o=>{if(o.isMesh)geo=o.geometry}); const mm=new T.MeshStandardMaterial({vertexColors:true,roughness:.75,normalMap:nm}); mm.color.setRGB(...color);
  mm.onBeforeCompile=x=>{x.fragmentShader=x.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=diffuseColor.rgb*'+glow.toFixed(2)+';')}; mm.customProgramCacheKey=()=>'p'+glow; const m=new T.InstancedMesh(geo,mm,n); m.frustumCulled=false; m.count=0; S.add(m); return m; };
// même ordre et mêmes teintes que AArcDragonBreath
const jet=[await pool('boum',[1,.95,.75],1.1,400),await pool('boum',[1,1,1],.8,400),await pool('boum',[1,.6,.5],.5,400),await pool('langue_1',[1,1,1],.75,400),await pool('volute',[.32,.27,.28],0,200)];
const mark=[await pool('segment',[1,.02,.3],1.5,200),await pool('chevron',[1,.02,.3],1.5,40),await pool('segment',[.3,.003,.09],.3,200)];
const flames=await pool('flamme_sol',[1,1,1],1.0,400), dust=await pool('volute',[.6,.55,.55],0,60), slash=[await pool('taille_1',[1,.02,.3],.6,1),await pool('taille_2',[1,.02,.3],.6,1),await pool('taille_3',[1,.02,.3],.6,1)];
function put(m,l){ m.count=l.length; l.forEach((x,i)=>m.setMatrixAt(i,x)); m.instanceMatrix.needsUpdate=true; }
const glow=new T.PointLight('#ff7326',0,14); S.add(glow);
const dir=(yaw,pitch)=>new T.Vector3(Math.sin(yaw*rad)*Math.cos(pitch*rad),Math.sin(pitch*rad),-Math.cos(yaw*rad)*Math.cos(pitch*rad));
const eul=(x,y,z)=>new T.Quaternion().setFromEuler(new T.Euler(x*rad,y*rad,z*rad)), fr=x=>x-Math.floor(x);
/** Repère dont Z (dans Unreal) suit d et dont le dessus reste en haut : ArcFx couche ainsi un « segment ». */
const lying=yaw=>{ const f=dir(yaw,0), u=up.clone(), s=new T.Vector3().crossVectors(f,u); return new T.Quaternion().setFromRotationMatrix(new M4().makeBasis(s,f,u.clone().negate().negate())); };
const cam=new T.PerspectiveCamera(2*Math.atan(Math.tan(27.5*rad)/(W/H))/rad,W/H,.1,200);
const say={ciel:'Du ciel : un seul grand jet balaie la bande annoncée',marche:'Au sol, il marche vers toi : plus de coin tranquille',souffle:'Souffle : le feu passe d\\u2019un bord à l\\u2019autre, il ne brûle que là où il passe',morsure:'Morsure',griffe:'Nouveau : coup de griffes devant lui',queue:'Coup de queue, si quelqu\\u2019un est derrière lui'};
const cv=document.createElement('canvas'); cv.width=W; cv.height=H; const c2=cv.getContext('2d'); document.body.append(cv);
window.draw=i=>{ const f=D.images[i], t=i/30;
  f.a.forEach((a,k)=>pose(cast[k],a,k?D.heros:D.noms));
  const J=[[],[],[],[],[]]; for(const p of f.j){ const q=p[0]===3||p[0]===0?new T.Quaternion().setFromUnitVectors(up,dir(p[5],p[6])):Q(-p[5]*rad).multiply(eul(p[6],0,0)); J[p[0]].push(new M4().compose(P(p[1],p[2],p[3]),q,new T.Vector3(p[4],p[4]*p[7],p[4]))); } J.forEach((l,k)=>put(jet[k],l));
  const K=[[],[],[]]; for(const m of f.m){ const z=D.sol+(m[0]===1?9:m[0]===2?4:7); if(m[0]===1)K[1].push(new M4().compose(P(m[1],m[2],z),Q(Math.PI/2-m[3]*rad),new T.Vector3(m[5]/100*m[6],.9,m[4]/100*m[6]))); else K[m[0]].push(new M4().compose(P(m[1],m[2],z),lying(m[3]),new T.Vector3(m[4]/100,m[5]/100,m[0]?.04:.12))); } K.forEach((l,k)=>put(mark[k],l));
  put(flames,f.g.map(a=>{const h=a[4]*.618,V=Math.sin((t*(1.6+fr(h))+h)*6.283),k=a[3];return new M4().compose(P(a[0],a[1],a[2]+2),Q(h*7).multiply(eul(9*V,0,0)),new T.Vector3((1-.12*V)*k,(1+.24*V)*k,(1-.12*V)*k));}));
  // poussière de l'atterrissage et trace des griffes, cherchées dans les dernières images
  const X=[]; slash.forEach(s=>s.count=0); let shake=0;
  for(let b=Math.max(0,i-22);b<=i;b++){ const e=D.images[b].fx, u=(i-b)/22; if(e[0]==='impact'||e[0]==='queue'){ if(e[0]==='impact')shake=.12*(1-u)*(1-u); for(let n=0;n<16;n++){const a=n*22.5+b,ra=(e[0]==='impact'?200:380)+430*Math.sqrt(u),s=(1.3+.5*fr(n*.37))*Math.sin(Math.PI*Math.min(1,.15+u*.85)); X.push(new M4().compose(P(e[1]+Math.cos(a*rad)*ra,e[2]+Math.sin(a*rad)*ra,D.sol+30+40*u),Q(n),new T.Vector3(s,s*.8,s)));} }
    if(e[0]==='morsure'&&i-b<9)for(let n=0;n<7;n++){const v=(i-b)/9,s=.9*(1-v);X.push(new M4().compose(P(e[1]+Math.cos(n)*180*v,e[2]+Math.sin(n)*180*v,D.sol+60+80*v),Q(n),new T.Vector3(s,s,s)));}
    if(e[0]==='griffe'&&i-b<8){const s=slash[Math.min(2,(i-b)>>1)]; s.count=1; s.setMatrixAt(0,new M4().compose(P(e[1],e[2],D.sol+90),Q(Math.PI/2-e[3]*rad),new T.Vector3(6.4,8,6.4*.95))); s.instanceMatrix.needsUpdate=true;} }
  put(dust,X);
  const h=f.j.filter(p=>p[0]<3); glow.intensity=h.length?90:0; if(h.length){const p=h[h.length>>1]; glow.position.copy(P(p[1],p[2],p[3]+220));}
  const a=32*rad, d=f.c[3]/100; cam.position.copy(P(f.c[0],f.c[1],f.c[2])).add(new T.Vector3(Math.sin(i*2.1)*shake,Math.sin(a)*d+Math.cos(i*2.7)*shake,Math.cos(a)*d)); cam.lookAt(cam.position.clone().add(new T.Vector3(0,-Math.sin(a),-Math.cos(a))));
  r.render(S,cam); c2.drawImage(r.domElement,0,0);
  let s=f.s; for(let b=i;b>Math.max(0,i-24)&&!say[s];b--)s=D.images[b].s; if(say[s]){ c2.font='bold 30px sans-serif'; const w=c2.measureText(say[s]).width; c2.fillStyle='rgba(0,0,0,.6)'; c2.fillRect((W-w)/2-20,H-74,w+40,50); c2.fillStyle='#fff'; c2.textAlign='center'; c2.fillText(say[s],W/2,H-39); } };
window.grab=()=>cv.toDataURL('image/jpeg',.93); window.ready=D.images.length;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = q.url.split('?')[0]; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = u === '/film' ? film : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage();
  p.on('pageerror', e => console.error(e)); p.on('console', m => m.type() === 'error' && console.error(m.text()));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 90000 });
  const n = await p.evaluate('ready'), shot = async i => Buffer.from((await p.evaluate(i => { draw(i); return grab(); }, i)).split(',')[1], 'base64');
  if (mode === 'image') for (const i of a1.split(',').map(Number)) fs.writeFileSync(`${out}-${i}.jpg`, await shot(Math.min(i, n - 1)));
  else {
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = +(a1 || 0); i < Math.min(n, +(a2 || n)); i++) if (!ff.stdin.write(await shot(i))) await new Promise(z => ff.stdin.once('drain', z));
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
