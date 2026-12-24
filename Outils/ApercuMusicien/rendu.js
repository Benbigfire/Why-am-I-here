// Dessine le film du musicien avec les vrais modèles et les vraies pièces d'effets. Leur mouvement est une approximation de celui du jeu.
//   node rendu.js film  <dossier de three.js> <sortie.mp4> <film.json>
//   node rendu.js image <dossier de three.js> <préfixe> <film.json> <numéros d'images...>
// La planche de poses se fait avec ../ApercuParade/rendu.js planche.
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [mode, three, out, film, ...only] = process.argv.slice(2), files = [film], art = path.join(__dirname, '../../Art');
const html = `<body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await Promise.all([...Array(${files.length}).keys()].map(i=>fetch('/f'+i).then(r=>r.json())));
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.25; document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.72,normalMap:nm,normalScale:new T.Vector2(.9,.9)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.45;')};
const AZ=-1.25; const S=new T.Scene(); S.background=new T.Color('#0a1a22'); const L=new GLTFLoader(), models={};
async function model(n,k=0){ const key=n+k; if(models[key])return models[key]; const g=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene,P=[]; g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(),walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false} S.add(root); return models[key]={root,P}; }
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])});
const I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f,names){ const R=delta(f.p[0]); m.root.position.set(-f.y*.01,0,f.x*.01); m.root.rotation.y=-f.w*Math.PI/180;
  for(const e of m.P){ let i=names.indexOf(e.name); if(i<0&&e.name.startsWith('visage_'))i=names.indexOf('visage'); const d=i>=0?delta(f.p[i]):I,p=e.par||R;
    e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); e.o.matrix.compose(e.t,e.q,e.s); } }
const fl=new T.Mesh(new T.PlaneGeometry(80,80),new T.MeshStandardMaterial({color:'#39454a',roughness:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true; {const uv=fl.geometry.attributes.uv; for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*40,uv.getY(i)*40);} S.add(fl);
const a=new T.DirectionalLight('#ffd0a0',2.6); a.position.set(-3,7,3); a.castShadow=true; a.shadow.mapSize.set(2048,2048); Object.assign(a.shadow.camera,{left:-9,right:9,top:9,bottom:-9,far:30}); a.shadow.bias=-.002; a.shadow.normalBias=.03; S.add(a);
const b=new T.DirectionalLight('#5aa0e0',2.2); b.position.set(4,4,-4); S.add(b,new T.HemisphereLight('#7fa6c0','#2a2018',1.1));
const cam=new T.PerspectiveCamera(28,1,.1,200), basic=(c,o=1)=>new T.MeshBasicMaterial({color:c,transparent:true,opacity:o});
const pc={}; async function piece(n){ if(!pc[n])pc[n]=(await L.loadAsync('/art/effets/'+n+'.glb')).scene; return pc[n]; }
for(const n of ['note','croches','pinata','bonbon','piste'])await piece(n);
const pool=[]; let used=0; const PAL=['#ffb347','#e8344e','#2fc0a8','#ffd23a'].map(c=>new T.Color(c).multiplyScalar(1.25));
function put(n,x,y,z,s,c,ry=0,rx=0,rz=0){ let q=pool.slice(used).findIndex(o=>o.n===n); if(q<0){const g=pc[n].clone(true),m=new T.MeshStandardMaterial({vertexColors:true,roughness:.7});g.traverse(o=>{if(o.isMesh){o.material=m;o.castShadow=true}});S.add(g);pool.push({n,g,m});q=pool.length-1-used;}
  const k=used+q;[pool[used],pool[k]]=[pool[k],pool[used]];const o=pool[used++];o.g.visible=s>0;o.g.position.set(-y*.01,z*.01,x*.01);o.g.rotation.set(rx,ry,rz,'YXZ');o.g.scale.setScalar(s);o.m.color.set(c||'#ffffff');o.m.emissive.set(c||'#ffffff').multiplyScalar(c?.35:0);return o.g;}
const HALF=new T.Quaternion().setFromAxisAngle(new T.Vector3(0,1,0),Math.PI/2),FACE=new T.Quaternion().setFromEuler(new T.Euler(-.86,AZ,0,'YXZ')).multiply(HALF);
const note=(i,x,y,z,s,w=0)=>put(i%3?'note':'croches',x,y,z,s,PAL[i%4]).quaternion.copy(FACE).multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(1,0,0),w));
const ring=(t,R,n)=>{ if(t<0||t>.85)return; const d=45+R*(1-Math.exp(-2.4*t)); for(let i=0;i<n;i++){const a=i/n*6.283+.3;note(i,Math.cos(a)*d,Math.sin(a)*d,110+150*t,.62*Math.min(1,(.85-t)/.3),.3*(i%2?1:-1));} };
window.size=(w,h)=>r.setSize(w,h); window.count=()=>D[0].frames.length; let shots=[];
async function show(d,i){ const f=d.frames[i],t=f.t,T0=t+.45; for(const k in models)models[k].root.visible=false; for(const o of pool)o.g.visible=false; used=0; const seen={};
  for(const x of f.a){const k=seen[x.m]=(seen[x.m]??-1)+1,m=await model(x.m,k); m.root.visible=true; pose(m,x,x.p.length===d.heros.length?d.heros:d.noms);}
  if(f.s===0)for(const q of [0,.6]){const u=((t%.6)+.6)%.6+q; if(t>=q)ring(u,330,7);}
  if(f.s===1){ if(i%90===0)shots=[]; const foes=f.a.slice(1); if(i%90>13&&(i%90-14)%18===0)for(const q of[-1,1])shots.push({x:60,y:0,a:q*.45,n:shots.length,e:foes[(shots.length*3)%foes.length],l:0});
    for(const s of shots){ if(s.dead)continue; const e=s.e,w=Math.atan2(e.y-s.y,e.x-s.x); s.a+=Math.max(-.245,Math.min(.245,w-s.a)); s.x+=Math.cos(s.a)*41; s.y+=Math.sin(s.a)*41; if(Math.hypot(e.x-s.x,e.y-s.y)<50)s.dead=1; else note(s.n,s.x,s.y,95,.8,.28*Math.sin(i*.5)); } }
  if(f.s===2){ring(t,560,14);}
  if(f.s===3&&t>=0){ const u=i%90; if(u<78){const q=Math.max(0,1-t/.25)**2,h=u>40&&u%8<4?.35:.1;put('pinata',330,0,105+500*q+8*Math.sin(t*5),1.35,null,Math.PI/2+.4*Math.sin(t*2.2),h*Math.sin(t*14),.15*Math.cos(t*3));}
    else{const v=(u-78)/30;for(let k=0;k<26;k++){const a=2.4*k,R=400*Math.sqrt((k+.5)/26);put('bonbon',330+Math.cos(a)*R*v*2.2,Math.sin(a)*R*v*2.2,Math.max(12,110+450*v-750*v*v),.55,PAL[k%4],a,k+v*8,0);}} }
  if(f.s===4&&t>=0&&t<.7)for(let k=0;k<12;k++){const a=(-.72+1.44*k/11),R=80+650*(1-Math.exp(-4*t));note(k,Math.cos(a)*R,Math.sin(a)*R,110,.75*Math.min(1,(.7-t)/.3),.3*(k%2?1:-1));}
  if(f.s===5&&t>=0){const g=Math.min(1,t/.2);put('piste',0,0,2,4.2*g,null,t*.2);for(let k=0;k<10;k++){const a=k*.6283+t*.6;note(k,Math.cos(a)*400*g,Math.sin(a)*400*g,k%2?95:60,.75,0);}}
  return f; }
function draw(x,y,w,h,el,az,dist,z,up=.9){ cam.position.set(Math.sin(az)*Math.cos(el)*dist,up+Math.sin(el)*dist,z+Math.cos(az)*Math.cos(el)*dist); cam.lookAt(0,up,z); cam.aspect=w/h; cam.updateProjectionMatrix(); const H=r.domElement.height; r.setViewport(x,H-y-h,w,h); r.setScissor(x,H-y-h,w,h); r.setScissorTest(true); r.render(S,cam); }
window.film=async i=>{ const f=await show(D[0],i); if(f.cam)draw(0,0,1280,720,...f.cam); else draw(0,0,1280,720,.86,AZ,f.s===3||f.s===4?11.5:f.s===1?11:10,f.s===1||f.s===3||f.s===4?2.2:0); return f; };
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
  await p.evaluate('size(1280,720)'); const n = await p.evaluate('count()'), Font = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', L = 3;
  if (mode === 'image') for (const i of only) { await p.evaluate(i => film(i).then(() => 0), +i); fs.writeFileSync(out + '-' + i + '.jpg', await shot()); }
  else {
    const V = ['Guitare, mode soutien \\: les alliés vont plus vite', 'L2 \\: mode attaque, les notes cherchent les ennemis', 'Danse endiablée \\: les ennemis dansent au lieu d’attaquer', 'Piñata \\: elle attire les monstres, puis éclate en bonbons', 'Grito \\: un cri qui repousse', 'Fiesta \\: les alliés frappent plus fort et vont plus vite'].map((t, i) => `drawtext=fontfile=${Font}:text='${t}':x=(w-tw)/2:y=h-70:fontsize=30:fontcolor=white:borderw=4:bordercolor=black@0.7:enable='between(t,${i * L},${(i + 1) * L - .02})'`);
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'mjpeg', '-i', '-', '-vf', V.join(','), '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = 0; i < n; i++) { await p.evaluate(i => film(i).then(() => 0), i); if (!ff.stdin.write(await shot())) await new Promise(z => ff.stdin.once('drain', z)); }
    ff.stdin.end(); await new Promise(z => ff.on('close', z));
  }
  await b.close(); srv.close();
});
