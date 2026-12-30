// Dessine un film de film.cpp avec les vrais modèles de Art/. Les lumières sont approximatives, le reste vient du code du jeu.
//   node rendu.js <dossier node_modules avec three> <film.json> image <sortie> 30,120,200     images fixes (sortie-30.jpg...)
//   node rendu.js <dossier node_modules avec three> <film.json> film <sortie.mp4>
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [three, film, mode, out, a1] = process.argv.slice(2), root = path.join(__dirname, '../..');
const html = `<meta charset=utf-8><style>@font-face{font-family:Titre;src:url(/Content/Arc/Police/Menu.ttf)}</style><body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await fetch('/film').then(r=>r.json()), W=1280, H=720, U=H/1080, th=D.theme; await document.fonts.load('60px Titre');
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.setSize(W,H); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.2;
const S=new T.Scene(), L=new GLTFLoader(), SKY=['#0b1420','#1a2130','#0c0605','#140f1c','#28406e','#c98a5a'][th], FOG=['#16202c','#3a4a66','#3a140a','#1c1526','#33507e','#c9905f'][th], FEU=['#ff8430','#ff9a4c','#ff6a26','#ffa040','#ff7a30','#ffb070'][th];
S.background=new T.Color(SKY); S.fog=new T.Fog(new T.Color(FOG),15,th===4?160:th===5?150:60);
const P=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100), up=new T.Vector3(0,1,0), rad=Math.PI/180, Q=a=>new T.Quaternion().setFromAxisAngle(up,a), M4=T.Matrix4;
const nm=await new T.TextureLoader().loadAsync('/Art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
function clay(tint,glow){ const m=new T.MeshStandardMaterial({vertexColors:true,roughness:.75,normalMap:nm,normalScale:new T.Vector2(.85,.85)}); m.color.setRGB(...tint);
  m.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*'+glow.toFixed(2)+';')}; m.customProgramCacheKey=()=>'c'+glow; return m; }
const files={}, load=async f=>files[f]??=(await L.loadAsync('/Art/'+f+'.glb')).scene;
const ARG=[[1,1,1],[.85,1.05,1.35],[1.05,.82,.74],[1.1,.92,.95],[.9,.97,1.15],[1,1,1]][th], MAT=[[1,1,1],ARG.map(a=>a*1.6),[1.3,1.1,1],ARG,[1.5,1.8,2.5],ARG.map(a=>a*1.09),[.4,.35,.4]].map(t=>clay(t,.75));
const groups={}; for(const i of D.items)(groups[i[0]+'#'+i[8]]??=[]).push(i);
const moving=[]; for(const k in groups){ const g=groups[k], sc=await load((g[0][0]==='nuage'?'effets/':'decor/')+g[0][0]); sc.updateMatrixWorld(true);
  sc.traverse(o=>{ if(!o.isMesh)return; const m=new T.InstancedMesh(o.geometry,MAT[g[0][8]],g.length), put=dy=>{g.forEach((i,n)=>m.setMatrixAt(n,new M4().compose(P(i[1],i[2]+(i[9]?dy(i):0),i[3]),Q((180-i[4])*rad),new T.Vector3(i[5],i[7],i[6])).multiply(o.matrixWorld))); m.instanceMatrix.needsUpdate=true;}; put(()=>0); if(g.some(i=>i[9]))moving.push(put); m.receiveShadow=true; m.castShadow=!/^(dalle|sol|pave)/.test(g[0][0]); m.frustumCulled=false; S.add(m); }); }
const Mid=P(...D.milieu);
if(th<4){ const f=new T.Mesh(new T.PlaneGeometry(300,300),new T.MeshStandardMaterial({color:'#0a0b0e',roughness:1})); f.rotation.x=-Math.PI/2; f.position.copy(Mid); f.position.y=P(0,0,320).y-.8; S.add(f); }
for(const w of D.eau||[]){ const f=new T.Mesh(new T.PlaneGeometry((w[3]-w[2])/100,(w[1]-w[0])/100),new T.MeshStandardMaterial({color:'#1b6a5e',roughness:.25,normalMap:nm,normalScale:new T.Vector2(.5,.5)})); f.rotation.x=-Math.PI/2; f.position.copy(P((w[0]+w[1])/2,(w[2]+w[3])/2,w[4])); f.receiveShadow=true; S.add(f); }
const sun=new T.DirectionalLight(th===4?'#cfe0ff':'#ffe2c4',th===5?3.2:1.8); sun.position.copy(Mid).add(new T.Vector3(-8,18,9)); sun.target.position.copy(Mid); sun.castShadow=true; sun.shadow.mapSize.set(2048,2048); Object.assign(sun.shadow.camera,{left:-20,right:20,top:18,bottom:-18,far:60}); sun.shadow.bias=-.002; sun.shadow.normalBias=.03;
const rim=new T.DirectionalLight(FEU,1.1); rim.position.copy(Mid).add(new T.Vector3(8,8,-12)); rim.target.position.copy(Mid); S.add(sun,sun.target,rim,rim.target,new T.HemisphereLight('#a8b4c8','#3a2a20',1.1));
for(const f of (D.feux||[]).slice(0,6)){ const l=new T.PointLight(FEU,30,9); l.position.copy(P(...f)); S.add(l); }
async function actor(n){ const g=(await load('personnages/'+n)).clone(true), m=clay([1,1,1],.45), list=[]; g.traverse(o=>{if(o.isMesh){o.material=m;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(), walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};list.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of list){root.add(e.o);e.o.matrixAutoUpdate=false;e.o.frustumCulled=false} S.add(root); return {root,P:list}; }
const cast=[]; for(const a of D.images[0].a)cast.push(await actor(a.m));
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])}), I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f){ const get=n=>{ if(Array.isArray(f.p)){const i=D.noms.indexOf(n);return i>=0?delta(f.p[i]):I} return f.p[n]?delta(f.p[n]):I }, R=get('racine'); m.root.position.copy(P(f.x,f.y,f.z)); m.root.rotation.y=Math.PI-f.w*rad; m.root.scale.setScalar(f.s||1);
  for(const e of m.P){ const d=get(e.name),p=e.par||R; e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); e.o.matrix.compose(e.t,e.q,e.s); } }
const cam=new T.PerspectiveCamera(40,W/H,.1,400), cv=document.createElement('canvas'); cv.width=W; cv.height=H; const c=cv.getContext('2d'); document.body.append(cv);
// la plaque de pâte : la même image que le jeu, teintée ; HudPad = 24, l'image est deux fois plus grande que la forme
const plein=await createImageBitmap(await fetch('/Art/ath/T_Ath_plein.png').then(r=>r.blob()));
function slab(x,y,w,h,col,a){ const tw=plein.width/2, tt=plein.height/2, px=24*w/(tw-48), py=24*h/(tt-48), o=new OffscreenCanvas(Math.ceil(w+2*px),Math.ceil(h+2*py)), k=o.getContext('2d'); k.drawImage(plein,0,0,o.width,o.height); k.globalCompositeOperation='multiply'; k.fillStyle=col; k.fillRect(0,0,o.width,o.height); k.globalCompositeOperation='destination-in'; k.drawImage(plein,0,0,o.width,o.height); c.globalAlpha=a; c.drawImage(o,x-px,y-py); c.globalAlpha=1; }
function say(s,x,y,px,col,al,line,font){ c.font=(font==='Titre'?'':'bold ')+px+'px '+(font||'Roboto, DejaVu Sans, sans-serif'); c.textAlign=al; c.textBaseline='middle'; if(line){c.strokeStyle='#050308';c.lineWidth=px*.2;c.lineJoin='round';c.strokeText(s,x,y)} c.fillStyle=col; c.fillText(s,x,y); return c.measureText(s).width; }
const wide=(s,px)=>{c.font=px+'px Titre';return c.measureText(s).width};
const CLAY=['#5b2f86','#7a4a22','#a8481c','#a5772c','#9c3216','#8a5a30'][th], WHO=['#c06cf2','#d98c40','#ff8a45','#ffb84d','#ff7326','#ffc070'][th];
window.draw=i=>{ const f=D.images[i], v=f.v; f.a.forEach((a,k)=>pose(cast[k],a)); for(const m of moving)m(x=>f.d1*x[9]);
  cam.fov=2*Math.atan(Math.tan(v[6]*rad/2)/(W/H))/rad; cam.updateProjectionMatrix(); cam.position.copy(P(v[0],v[1],v[2])); cam.lookAt(P(v[3],v[4],v[5])); r.render(S,cam); c.drawImage(r.domElement,0,0);
  c.fillStyle='#000'; const b=H*.11*f.b; c.fillRect(0,0,W,b); c.fillRect(0,H-b,W,b);
  if(f.d>0){ c.globalAlpha=f.d; const y=H-H*.11; say(D.nom,W/2,y-108*U,28*U,WHO,'center',1); say(D.phrase,W/2,y-58*U,40*U,'#f2e3c2','center',1); c.globalAlpha=1; }
  if(f.c){ const [sw,sh,ni,al]=f.c, N=[...D.nom.toUpperCase()], name=N.join(''), Max=W*.5, Cx=W*.705, Cy=H*.6; let px=104*U, w=wide(name,px); if(w>Max-90*U){px*=(Max-90*U)/w;w=wide(name,px)}
    if(ni>0){ let np=42*U,nw=wide(D.surnom,np); if(nw>Max-50*U){np*=(Max-50*U)/nw;nw=wide(D.surnom,np)} const ny=Cy+px*.62+np*.95*ni,nx=Cx+26*U; slab(nx-nw/2-28*U,ny-np*.72,nw+56*U,np*1.44,'#f2e3c2',al*ni); c.globalAlpha=al*ni; say(D.surnom,nx,ny,np,'#0a0610','center',0,'Titre'); c.globalAlpha=1; }
    const pw=(w+90*U)*sw,ph=px*1.5*sh; slab(Cx-pw/2,Cy-ph/2,pw,ph,CLAY,al); c.globalAlpha=al;
    N.forEach((ch,n)=>{ const [s,l]=f.l[n]; if(s<=0)return; say(ch,Cx-w/2+wide(N.slice(0,n+1).join(''),px)-wide(ch,px)/2,Cy+px*l,px*s,'#f2e3c2','center',1,'Titre'); }); c.globalAlpha=1; } };
window.grab=()=>cv.toDataURL('image/jpeg',.93); window.ready=D.images.length;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = decodeURIComponent(q.url.split('?')[0]); if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = u === '/film' ? film : u.startsWith('/three/') ? path.join(three, u) : path.join(root, u);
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
    for (let i = 0; i < n; i++) if (!ff.stdin.write(await shot(i))) await new Promise(z => ff.stdin.once('drain', z));
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
