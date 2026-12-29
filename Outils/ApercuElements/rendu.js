// Dessine les scènes de ./scenes avec les vrais modèles et le texte de shader du jeu (Art/source/elements.hlsl), sans Unreal.
//   node rendu.js <dossier de three.js> <dossier des scènes> <scène> <sortie> image 12,40,90     images fixes (sortie-12.jpg…)
//   node rendu.js <dossier de three.js> <dossier des scènes> <scène> <sortie.mp4> film [début fin]
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const [three, dir, name, out, mode, a1, a2] = process.argv.slice(2), art = path.join(__dirname, '../../Art');
const [uv, couleur] = fs.readFileSync(path.join(art, 'source/elements.hlsl'), 'utf8').split(/^\/\/---.*$/m).slice(1);
const glsl = `
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define lerp mix
#define ddx dFdx
#define ddy dFdy
#undef saturate
#define saturate(x) clamp(x,0.0,1.0)
uniform sampler2D tSol,tHaut; uniform float Demi,TGame; varying vec3 vGame;
vec2 ElUv(vec3 P){${uv}}
vec3 ElCouleur(vec3 P,vec4 S,float Sol,float T,out float Opacite,out vec3 Relief,out float Rugosite,out vec3 Lueur){${couleur}}
`;
const html = `<meta charset=utf-8><body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await fetch('/s/${name}.json').then(r=>r.json()), B=new Uint8Array(await fetch('/s/${name}.bin').then(r=>r.arrayBuffer())), G=D.g, W=1280, H=720;
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.setSize(W,H); r.shadowMap.enabled=true; r.shadowMap.autoUpdate=false; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.25;
const S=new T.Scene(); S.background=new T.Color('#05070a'); const L=new GLTFLoader(), files={};
const P=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const sol=new T.DataTexture(new Uint8Array(G*G*4),G,G); sol.minFilter=sol.magFilter=T.LinearFilter;
const haut=new T.DataTexture(new Float32Array(D.sol),G,G,T.RedFormat,T.FloatType); haut.needsUpdate=true;
const U={tSol:{value:sol},tHaut:{value:haut},Demi:{value:D.demi},TGame:{value:0}};
const GLSL=${JSON.stringify(glsl)};
function clay(tint,glow=.75,decal=true){ const m=new T.MeshStandardMaterial({vertexColors:true,roughness:.78,normalMap:nm,normalScale:new T.Vector2(.8,.8)}); m.color.setRGB(...tint);
  m.onBeforeCompile=s=>{ s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*'+glow.toFixed(2)+';');
    if(!decal)return; Object.assign(s.uniforms,U);
    s.vertexShader='varying vec3 vGame;\\n'+s.vertexShader.replace('#include <project_vertex>','#include <project_vertex>\\n{vec4 q=vec4(transformed,1.);\\n#ifdef USE_INSTANCING\\nq=instanceMatrix*q;\\n#endif\\nq=modelMatrix*q; vGame=vec3(-q.z,q.x,q.y)*100.;}');
    s.fragmentShader=GLSL+s.fragmentShader.replace('#include <normal_fragment_maps>','#include <normal_fragment_maps>\\n{ float O,Ru; vec3 N,E; vec4 Im=texture2D(tSol,ElUv(vGame)); float So=texture2D(tHaut,(vGame.yx+Demi)/(2.*Demi)).r; vec3 C=ElCouleur(vGame,Im,So,TGame,O,N,Ru,E); if(So<.5&&So>-.5&&vGame.z<-20.)O=0.; diffuseColor.rgb=mix(diffuseColor.rgb,C,O); roughnessFactor=mix(roughnessFactor,Ru,O); normal=normalize(mix(normal,(viewMatrix*vec4(N.y,N.z,-N.x,0.)).xyz,O)); totalEmissiveRadiance+=E; }'); };
  return m; }
const ARG=[[1,1,1],[.85,1.05,1.35],[1.05,.82,.74],[1.1,.92,.95],[.9,.97,1.15]][D.floor-1], TINT=[[1,1,1],ARG.map(a=>a*1.6),[1.2,1.2,1.1],ARG,[1.5,1.8,2.5],ARG.map(a=>a*1.09)], MAT=TINT.map(t=>clay(t));
const load=async f=>files[f]??=(await L.loadAsync('/art/'+f+'.glb')).scene;
const groups={}; for(const i of D.items)(groups[i[0]+'#'+i[8]]??=[]).push(i);
const up=new T.Vector3(0,1,0), Q=(a)=>new T.Quaternion().setFromAxisAngle(up,a), M4=new T.Matrix4();
for(const k in groups){ const g=groups[k], sc=await load('decor/'+g[0][0]); sc.updateMatrixWorld(true);
  sc.traverse(o=>{ if(!o.isMesh)return; const m=new T.InstancedMesh(o.geometry,MAT[g[0][8]],g.length); g.forEach((i,n)=>m.setMatrixAt(n,M4.compose(P(i[1],i[2],i[3]),Q((180-i[4])*Math.PI/180),new T.Vector3(i[5],i[7],i[6])).multiply(o.matrixWorld))); m.castShadow=m.receiveShadow=true; m.frustumCulled=false; S.add(m); }); }
const C0=P(...D.c);
{ const f=new T.Mesh(new T.PlaneGeometry(60,60),new T.MeshStandardMaterial({color:'#0a0b0e',roughness:1})); f.rotation.x=-Math.PI/2; f.position.copy(C0); f.position.y-=.12; f.receiveShadow=true; S.add(f); }
// personnages : le visage regarde +Z dans le .glb
const chars=[]; for(const c of D.chars){ const g=(await load('personnages/'+c[0])).clone(true), m=clay([1,1,1],.6,false); m.emissive=new T.Color(0,0,0); g.traverse(o=>{if(o.isMesh){o.material=m;o.castShadow=o.receiveShadow=true;} if(o.name.startsWith('visage_'))o.visible=o.name==='visage_neutre';});
  g.position.copy(P(c[1],c[2],D.c[2]+1)); g.rotation.y=Math.PI-c[3]*Math.PI/180; g.scale.setScalar(c[4]); S.add(g); chars.push({g,m,k:c[4],cell:Math.floor((c[1]+D.demi)/50)*G+Math.floor((c[2]+D.demi)/50),hit:-9}); }
const sun=new T.DirectionalLight('#ffe0bc',2.3); sun.position.copy(C0).add(new T.Vector3(-5,11,3)); sun.target.position.copy(C0); sun.castShadow=true; sun.shadow.mapSize.set(2048,2048); Object.assign(sun.shadow.camera,{left:-11,right:11,top:11,bottom:-11,far:40}); sun.shadow.bias=-.002; sun.shadow.normalBias=.02;
const moon=new T.DirectionalLight('#7fa8ff',1.0); moon.position.copy(C0).add(new T.Vector3(6,6,-9)); moon.target.position.copy(C0); S.add(sun,sun.target,moon,moon.target,new T.HemisphereLight('#7f98b0','#1c1612',1.1));
for(const f of D.fires){ const p=P(...f); if(p.distanceTo(C0)<14){const l=new T.PointLight('#ff8a3c',40,8); l.position.copy(p).y+=2.2; S.add(l);} }
const cam=new T.PerspectiveCamera(40,W/H,.1,200), pit=56*Math.PI/180, dist=D.dist/100*1.25; cam.position.copy(C0).add(new T.Vector3(0,Math.sin(pit)*dist,Math.cos(pit)*dist)); cam.lookAt(C0);
const pool=async(f,color,glow,n)=>{ const s=await load('effets/'+f); let geo; s.traverse(o=>{if(o.isMesh)geo=o.geometry}); const m=new T.InstancedMesh(geo,clay(color,0,false),n); const mm=m.material; mm.onBeforeCompile=x=>{x.fragmentShader=x.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=diffuseColor.rgb*'+glow.toFixed(2)+';')}; m.frustumCulled=false; m.count=0; S.add(m); return m; };
const flames=await pool('flamme_sol',[1,.8,.6],.45,400), steam=await pool('fumee',[.8,.86,.9],.12,200), bolts=await pool('segment',[1,.62,.07],1.6,900);
const glow=[0,1].map(()=>{const l=new T.PointLight('#ff7a22',0,8.5);S.add(l);return l});
const fr=x=>x-Math.floor(x), eul=(x,y,z)=>new T.Quaternion().setFromEuler(new T.Euler(x*Math.PI/180,y*Math.PI/180,z*Math.PI/180));
const cv=document.createElement('canvas'); cv.width=W; cv.height=H; const c2=cv.getContext('2d'); document.body.append(cv);
// vapeur : rejouée depuis le début, donc la même quelle que soit l'image demandée
const puffs=[]; D.images.forEach(f=>f.p.forEach((p,i)=>puffs.push({p,t:f.t,s:.45+.35*fr(p[0]*.37+p[1]*.11+i*.618)})));
function put(m,L){ m.count=L.length; L.forEach((x,i)=>m.setMatrixAt(i,x)); m.instanceMatrix.needsUpdate=true; }
let first=true;
window.draw=i=>{ const f=D.images[i], t=f.t; U.TGame.value=t; sol.image.data.set(B.subarray(i*G*G*4,(i+1)*G*G*4)); sol.needsUpdate=true;
  put(flames,f.f.slice(0,400).map(a=>{ const Ph=a[4]*.618,V=Math.sin((t*(1.6+fr(Ph))+Ph)*2*Math.PI),k=a[3]; return new T.Matrix4().compose(P(a[0],a[1],a[2]+2),eul(-55*a[5],0,-55*a[6]).multiply(eul(-26,0,0)).multiply(eul(9*V,fr(Ph*7)*360,0)),new T.Vector3((1-.12*V)*k,(1+.24*V)*k,(1-.12*V)*k)); }));
  put(steam,puffs.filter(p=>t>=p.t&&t<p.t+1.1).slice(-40).map(p=>{const K=(t-p.t)/1.1,s=p.s*(.35+.9*Math.sin(K*Math.PI)); return new T.Matrix4().compose(P(p.p[0],p.p[1],p.p[2]+20+110*K),Q(p.p[0]+K),new T.Vector3(s,s,s)); }));
  const X=[]; if(f.n){ const N=f.n, show=new Set(), tr=k=>{for(;k>=0&&!show.has(k);k=N[k][1])show.add(k)}; for(const c of chars){const k=N.findIndex(n=>n[0]===c.cell); if(k>=0){tr(k); if(N[k][2]<=f.age)c.hit=t-(f.age-N[k][2]);}} for(let k=1;k<=5;k++)tr(N.length-1-Math.floor((N.length-1)*(k-1)/7));
    const J=k=>{const C=N[k][0]; return P((Math.floor(C/G)+.5)*50-D.demi+34*(fr(C*.7548777)-.5),(C%G+.5)*50-D.demi+34*(fr(C*.5698403)-.5),D.sol[C]+12)};
    for(const k of show){const s=f.age-N[k][2]; if(N[k][1]<0||s<0||s>.24)continue; const a=J(N[k][1]),b=J(k),d=b.clone().sub(a),w=.115*(1-.7*s/.24); X.push(new T.Matrix4().compose(a,new T.Quaternion().setFromUnitVectors(up,d.clone().normalize()),new T.Vector3(w,d.length()*1.05,w)));}
    if(f.age<.2){const b=P(f.bolt[0],f.bolt[1],D.c[2]); let a=b.clone(); for(let k=0;k<7;k++){const q=b.clone().add(new T.Vector3((fr(k*.618+f.age*9)-.5)*.7,(k+1)*.8,(fr(k*.37)-.5)*.5)),d=q.clone().sub(a); X.push(new T.Matrix4().compose(a,new T.Quaternion().setFromUnitVectors(up,d.clone().normalize()),new T.Vector3(.2,d.length()*1.05,.2))); a=q;}} }
  put(bolts,X);
  for(const c of chars){const s=t-c.hit, on=s>=0&&s<.35; c.m.emissive.setRGB(on?.5:0,on?.42:0,on?.12:0); c.g.scale.set(c.k*(on?1.1:1),c.k*(on?.86:1),c.k*(on?1.1:1));}
  const at=[],n=[0,0]; for(const a of f.f){const p=P(a[0],a[1],a[2]); for(let k=0;k<2;k++){ if(n[k]&&p.distanceTo(at[k])>5.5)continue; at[k]=n[k]?at[k].lerp(p,1/(n[k]+1)):p; n[k]++; break; }} glow.forEach((l,k)=>{l.intensity=n[k]?Math.min(28,5*n[k])*1.4:0; if(n[k])l.position.copy(at[k]).y+=1.9;});
  if(first){r.shadowMap.needsUpdate=true;first=false;} r.render(S,cam); c2.drawImage(r.domElement,0,0);
  c2.font='bold 32px sans-serif';c2.textAlign='left';c2.fillStyle='rgba(0,0,0,.55)';c2.fillRect(24,H-76,c2.measureText(D.titre).width+36,52);c2.fillStyle='#fff';c2.fillText(D.titre,42,H-39);
  if(f.v!==1){c2.font='bold 30px sans-serif';c2.textAlign='right';c2.fillStyle='rgba(0,0,0,.55)';const s=f.v>1?'accéléré  '+Math.round(t)+' s':'ralenti';c2.fillRect(W-c2.measureText(s).width-52,24,c2.measureText(s).width+34,46);c2.fillStyle='#fff';c2.fillText(s,W-35,57);} };
window.grab=()=>cv.toDataURL('image/jpeg',.93); window.ready=D.images.length;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = q.url.split('?')[0]; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = u.startsWith('/s/') ? path.join(dir, u.slice(3)) : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage();
  p.on('pageerror', e => console.error(e)); p.on('console', m => m.type() === 'error' && console.error(m.text().slice(0, 1500)));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const n = await p.evaluate('window.ready'), shot = async i => Buffer.from((await p.evaluate(i => { draw(i); return grab(); }, i)).split(',')[1], 'base64');
  if (mode === 'image') for (const i of a1.split(',')) fs.writeFileSync(`${out}-${i}.jpg`, await shot(+i));
  else {
    const f = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-c:v', 'mjpeg', '-r', '12', '-i', '-', '-c:v', 'libx264', '-crf', '18', '-pix_fmt', 'yuv420p', '-r', '24', out], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = +(a1 || 0); i < +(a2 || n); i++) f.stdin.write(await shot(i));
    f.stdin.end(); await new Promise(k => f.on('close', k));
  }
  await b.close(); srv.close();
});
