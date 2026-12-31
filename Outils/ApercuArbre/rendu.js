// Dessine les petits films de l'arbre (film.cpp) avec les vrais modèles ; les effets sont refaits à la main.
//   node rendu.js film <dossier de three.js> <dossier de sortie> f.json     une image jpg par pas : 0000.jpg...
//   node rendu.js planches <dossier de three.js> <dossier de sortie> f.json <scènes...>     seulement les 48 images dont planches.py a besoin
//   node rendu.js image <dossier de three.js> <préfixe> f.json <numéros...>
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path');
const [mode, three, out, film, ...only] = process.argv.slice(2), files = [film], art = path.join(__dirname, '../../Art');
const html = `<body style="margin:0;background:#000"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import {GLTFLoader} from '/three/examples/jsm/loaders/GLTFLoader.js';
const D=await Promise.all([...Array(${files.length}).keys()].map(i=>fetch('/f'+i).then(r=>r.json())));
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.shadowMap.enabled=true; r.toneMapping=T.ACESFilmicToneMapping; r.toneMappingExposure=1.02; document.body.append(r.domElement);
const nm=await new T.TextureLoader().loadAsync('/art/argile_normal.png'); nm.wrapS=nm.wrapT=T.RepeatWrapping;
const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.72,normalMap:nm,normalScale:new T.Vector2(.9,.9)});
mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=vColor.rgb*vColor.a*.45;')};
const AZ=-1.25; const S=new T.Scene(); S.background=new T.Color('#d98a55'); const L=new GLTFLoader(), models={};
async function model(n,k=0){ const key=n+k; if(models[key])return models[key]; const g=(await L.loadAsync('/art/personnages/'+n+'.glb')).scene,P=[]; g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true;}});
  const root=new T.Group(),walk=(o,par)=>{const e={o,name:o.name,rest:o.position.clone(),par,q:new T.Quaternion(),s:new T.Vector3(1,1,1),t:new T.Vector3()};P.push(e);for(const c of [...o.children])walk(c,e)};
  for(const c of [...g.children])walk(c,null); for(const e of P){root.add(e.o);e.o.matrixAutoUpdate=false} S.add(root); return models[key]={root,P}; }
const delta=a=>({t:new T.Vector3(-a[1],a[2],a[0]).multiplyScalar(.01),q:new T.Quaternion(a[4],-a[5],-a[3],a[6]),s:new T.Vector3(a[8],a[9],a[7])});
const I={t:new T.Vector3(),q:new T.Quaternion(),s:new T.Vector3(1,1,1)};
function pose(m,f,names){ const R=delta(f.p[0]); m.root.rotation.set(f.r||0,-f.w*Math.PI/180,0,'YXZ'); m.root.scale.set(f.k,f.v,f.k); const up=f.r?.7:0,ce=new T.Vector3(0,up*f.k,0).applyEuler(m.root.rotation); m.root.position.set(-f.y*.01-ce.x,f.z*.01+up*f.k-ce.y,f.x*.01-ce.z); if(f.q){m.root.quaternion.set(...f.q).multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(0,1,0),-f.w*Math.PI/180));m.root.position.set(...f.c).sub(new T.Vector3(0,.72*f.v,0).applyQuaternion(m.root.quaternion));}
  for(const e of m.P){ let i=names.indexOf(e.name); if(i<0&&e.name.startsWith('visage_'))i=names.indexOf('visage'); const d=i>=0?delta(f.p[i]):I,p=e.par||R;
    e.s.copy(p.s).multiply(d.s); e.q.copy(p.q).multiply(d.q); e.t.copy(e.rest).add(d.t).multiply(p.s).applyQuaternion(p.q).add(p.t);
    if(e.name.startsWith('visage_'))e.o.visible=e.name===(f.f.startsWith('visage_')?f.f:'visage_'+f.f); e.o.matrix.compose(e.t,e.q,e.s); } }
const fl=new T.Mesh(new T.PlaneGeometry(160,160),new T.MeshStandardMaterial({color:'#c9834c',roughness:.9,normalMap:nm})); fl.rotation.x=-Math.PI/2; fl.receiveShadow=true; {const uv=fl.geometry.attributes.uv; for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*40,uv.getY(i)*40);} S.add(fl);
const a=new T.DirectionalLight('#ffe0b8',2.7); a.position.set(-3,7,3); a.castShadow=true; a.shadow.mapSize.set(2048,2048); Object.assign(a.shadow.camera,{left:-14,right:14,top:14,bottom:-14,far:40}); a.shadow.bias=-.002; a.shadow.normalBias=.03; S.add(a);
const b=new T.DirectionalLight('#5aa0e0',2.2); b.position.set(4,4,-4); S.add(b,new T.HemisphereLight('#7fa6c0','#2a2018',1.1));
const cam=new T.PerspectiveCamera(28,1,.1,200), basic=(c,o=1)=>new T.MeshBasicMaterial({color:c,transparent:true,opacity:o});
const pc={}; async function piece(n){ if(!pc[n])pc[n]=(await L.loadAsync('/art/effets/'+n+'.glb')).scene; return pc[n]; }
for(const n of ['nuage_orage','mare','flamme_sol','flamme_1','boule','fumee','onde','impact','eclat','miette','boule_feu','croix','etoile','croissant','sillage','goutte','fleche','note','pointe','anneau','onde_fine'])await piece(n);
const pool=[]; let used=0; const PAL=['#ffb347','#e8344e','#2fc0a8','#ffd23a'].map(c=>new T.Color(c).multiplyScalar(1.25));
function put(n,x,y,z,s,c,ry=0,rx=0,rz=0){ let q=pool.slice(used).findIndex(o=>o.n===n); if(q<0){const g=pc[n].clone(true),m=new T.MeshStandardMaterial({vertexColors:true,roughness:.7});g.traverse(o=>{if(o.isMesh){o.material=m;o.castShadow=true}});S.add(g);pool.push({n,g,m});q=pool.length-1-used;}
  const k=used+q;[pool[used],pool[k]]=[pool[k],pool[used]];const o=pool[used++];o.g.visible=s>0;o.g.position.set(-y*.01,z*.01,x*.01);o.g.rotation.set(rx,ry,rz,'YXZ');o.g.scale.setScalar(s);o.m.color.set(c||'#ffffff');o.m.emissive.set(c||'#ffffff').multiplyScalar(c?.35:0);return o.g;}

const decor=[];for(const [n,x,y,k,w,only] of [['desert_cactus_1',420,-560,1],['desert_cactus_2',-250,520,1],['desert_rocher_1',760,520,1],['desert_rocher_2',-420,-560,.8],
  ['western_maison',150,-760,1,90,6],['western_maison_rondins',1150,-780,1,90,6],['western_puits',420,250,1,0,6],['western_tonneau',-60,-330,1,0,6],['western_tonneau',10,-360,1,40,6],['western_chariot',980,330,1,30,6],['desert_cactus_3',1560,-330,1,0,6],['desert_rocher_1',1900,-380,1,0,6],['desert_cactus_1',2300,-420,1,0,6],
  ['western_tonneau',560,-250,1,0,7],['desert_rocher_3',120,-330,1,0,7]]){const g=(await L.loadAsync('/art/decor/'+n+'.glb')).scene;g.traverse(o=>{if(o.isMesh){o.material=mat;o.castShadow=o.receiveShadow=true}});g.position.set(-y*.01,0,x*.01);g.rotation.y=-(w||0)*Math.PI/180;g.scale.setScalar(k);S.add(g);decor.push([g,only]);}
const wood=c=>new T.MeshStandardMaterial({color:c,roughness:.8,normalMap:nm}),trap=new T.Group(),lid=new T.Group(),hole=new T.Mesh(new T.CircleGeometry(.66,4,Math.PI/4),new T.MeshBasicMaterial({color:'#ffb63a',toneMapped:false}));
for(let q=0;q<5;q++){const m=new T.Mesh(new T.BoxGeometry(.21,.07,1.1),wood(q%2?'#6b4426':'#7d5230'));m.position.set(-.46+q*.23,.05,.55);m.castShadow=m.receiveShadow=true;lid.add(m)}
for(const [x,z,w,d] of [[0,-.6,1.36,.13],[0,.6,1.36,.13],[-.62,0,.13,1.3],[.62,0,.13,1.3]]){const m=new T.Mesh(new T.BoxGeometry(w,.16,d),wood('#4d2f1b'));m.position.set(x,.05,z);m.castShadow=true;trap.add(m)}
lid.position.z=-.55;hole.rotation.x=-Math.PI/2;hole.position.y=.03;trap.add(lid,hole);trap.position.set(0,0,3.3);S.add(trap);
const rnd=n=>{const v=Math.sin(n*127.1+311.7)*43758.5453;return v-Math.floor(v)}, cl=v=>Math.max(0,Math.min(1,v));
const boltM=new T.MeshBasicMaterial({color:'#fff6b0',toneMapped:false}),haloM=new T.MeshBasicMaterial({color:'#ffb400',transparent:true,opacity:.55,toneMapped:false,depthWrite:false}); let bolts=[];
const lamp=new T.PointLight('#ffe27a',0,16,1.4); S.add(lamp);
function bolt(p,q,seed,w=.05){const A=new T.Vector3(-p[1],p[2],p[0]).multiplyScalar(.01),B=new T.Vector3(-q[1],q[2],q[0]).multiplyScalar(.01),n=7,pts=[];for(let i=0;i<=n;i++){const v=A.clone().lerp(B,i/n);if(i&&i<n)v.add(new T.Vector3(rnd(seed+i)-.5,rnd(seed+i+40)-.5,rnd(seed+i+80)-.5).multiplyScalar(.13*A.distanceTo(B)));pts.push(v);}
  const c=new T.CurvePath();for(let i=0;i<n;i++)c.add(new T.LineCurve3(pts[i],pts[i+1]));for(const [m,k] of [[boltM,1],[haloM,2.6]]){const g=new T.Mesh(new T.TubeGeometry(c,n*2,w*k,6),m);S.add(g);bolts.push(g);} lamp.position.copy(B).setY(B.y+1);lamp.intensity=26;}
const cone=new T.Mesh(new T.CylinderGeometry(.55,2.1,2.1,22,6,true),new T.MeshStandardMaterial({color:'#5a3526',roughness:.85,normalMap:nm,side:T.DoubleSide})); {const p=cone.geometry.attributes.position;for(let i=0;i<p.count;i++){const k=1+.16*Math.sin(5*Math.atan2(p.getX(i),p.getZ(i))+p.getY(i)*2);p.setX(i,p.getX(i)*k);p.setZ(i,p.getZ(i)*k);}cone.geometry.computeVertexNormals();} cone.castShadow=cone.receiveShadow=true; S.add(cone);
const ball=new T.Mesh(new T.IcosahedronGeometry(1,24),new T.MeshStandardMaterial({color:'#a81e18',roughness:.7,normalMap:nm,normalScale:new T.Vector2(1.2,1.2)}));{const p=ball.geometry.attributes.position;for(let i=0;i<p.count;i++){const x=p.getX(i),y=p.getY(i),z=p.getZ(i),k=.94+.05*Math.sin(5*x+3*y)*Math.sin(4*z-2*x)+.03*Math.sin(9*y+5*z);p.setXYZ(i,x*k,y*k,z*k);}ball.geometry.computeVertexNormals();}ball.castShadow=ball.receiveShadow=true;S.add(ball);
const LAVA=['#e02400','#f04a00','#ff8a00'], pop=u=>{u=cl(u);const w=u-1;return 1+2.9*w*w*w+1.9*w*w;};
const glow=(o,c,k)=>{o&&pool[used-1].m.emissive.set(c).multiplyScalar(k)};
window.size=(w,h)=>r.setSize(w,h); window.count=()=>D[0].frames.length; let shots=[];
async function show(d,n){ const f=d.frames[n],i=f.i,s=f.s; for(const k in models)models[k].root.visible=false; for(const o of pool)o.g.visible=false; used=0; const seen={};
  for(const g of bolts){S.remove(g);g.geometry.dispose()} bolts=[]; lamp.intensity=0; lamp.color.set(s===3?'#ff7a20':'#ffe27a'); cone.visible=ball.visible=trap.visible=false; for(const [g,only] of decor)g.visible=only===undefined||only===s; if(s===6){decor[0][0].visible=decor[1][0].visible=false}
  for(const x of f.a){const k=seen[x.m]=(seen[x.m]??-1)+1,m=await model(x.m,k); m.root.visible=x.k>.02; if(x.k>.02)pose(m,x,x.p.length===d.heros.length?d.heros:d.noms);}
  const h=f.a[0],foes=f.a.slice(1),tip=[h.x+60,h.y+35,165],mid=e=>[e.x,e.y,e.z+75];
  const spark=(e,k)=>{for(let q=0;q<5;q++){const a=q*1.257+i*.4;put('eclat',e.x+Math.cos(a)*62,e.y+Math.sin(a)*62,e.z+70+40*Math.sin(q*2+i),.5*k,'#ffd52a',a,1.2);}};
  if(f.e){for(const [n,x,y,z,k,c,g,ry,rx] of f.e){put(n,x,y,z,k,c,ry,rx).traverse(o=>{if(o.isMesh)o.castShadow=n!=='nuage_orage'});glow(1,c,g);if(g>=.8&&c.startsWith('#ff')&&!lamp.intensity){lamp.color.set(c);lamp.position.set(-y*.01,2,x*.01);lamp.intensity=9}} for(const l of f.l)bolt(...l); return f;}
  if(s===0)for(const q of [21,77]){const u=i-q;if(u>=0&&u<16){let p=tip;foes.forEach((e,k)=>{if(u>=k*3)bolt(p,mid(e),k*17+(i>>1)*5,.05*(1-u/20));p=mid(e)});} foes.forEach((e,k)=>{const v=u-k*3;if(v>=0&&v<20)spark(e,1-v/20)});}
  if(s===1){ put('mare',420,0,1,3.4*pop((i+4)/14),'#1478d8'); for(const q of [33,87]){const u=i-q;if(u>=0&&u<22){bolt(tip,mid(foes[2]),(i>>1)*5,.06*(1-u/26));if(u>1)foes.forEach((e,k)=>{bolt(mid(e),mid(foes[(k+1)%6]),k*31+(i>>1)*7,.045*(1-u/26));if(k%2)bolt(mid(e),mid(foes[(k+3)%6]),k*37+(i>>1)*7,.03)});foes.forEach(e=>spark(e,1-u/22));}} }
  if(s===2&&i>14){ const g=pop((i-14)/20),cx=h.x+60; for(let q=0;q<9;q++){const a=q*.698+i*.035,R=q?235:0;put('nuage_orage',cx+Math.cos(a)*R*g,Math.sin(a)*R*g*1.05,430+18*Math.sin(q*2+i*.12),(q?1.35:2.1)*g,q%2?'#56689c':'#6f82b8',-a);}
    for(let q=0;q<26;q++){const u=(i*.09+rnd(q))%1,a=q*2.4,R=300*Math.sqrt(q/26);if(i>28)put('miette',cx+Math.cos(a)*R,Math.sin(a)*R,390*(1-u),.35,'#2a8cf0');}
    foes.forEach((e,k)=>{const u=i-(40+9*k);if(u>=-1&&u<9){const g0=[-80+105*k,(k%2?1:-1)*(170+35*(k%3)),0];bolt([cx+(g0[0]-cx)*.5,g0[1]*.6,400],g0,k*13+(i>>1)*5,.11*(1-u/11));put('onde',g0[0],g0[1],3,.5+.17*u,'#ffd52a');}}); if(i>34&&i%11<4)bolt([cx+150*Math.cos(i),150*Math.sin(i),400],[cx+260*Math.cos(i*3),260*Math.sin(i*3),0],i>>1,.05); }
  if(s===3&&i>=22){ const g=pop((i-22)/10); cone.visible=true;cone.scale.setScalar(g);cone.position.set(0,1.05*g,2.5); lamp.position.set(0,3.4,2.5);lamp.intensity=26+9*Math.sin(i*.9);
    put('mare',250,0,205*g,.5*g,LAVA[1]);glow(1,LAVA[0],.7);
    for(let q=0;q<46;q++){const T1=34,u=((i-24+q*T1/46*3)%T1)/T1,b=i-24-u*T1;if(b<0)continue;const a=q*2.4,v=100+250*rnd(q+3),z=210+640*u*1.6-820*u*u*1.55;if(z>0){put('boule',250+Math.cos(a)*v*u*1.5,Math.sin(a)*v*u*1.5,z,(.16+.2*rnd(q))*(1-.3*u),LAVA[q%3]);glow(1,LAVA[q%3],.7);}}
    for(let q=0;q<4;q++){const u=(i*.02+q/4)%1;put('fumee',250+40*Math.sin(q*3+i*.05),30*Math.cos(q*2),330+330*u,(.5+1.1*u)*cl((1-u)*3),'#4a3a38');}
    const run=cl((i-40)/44); for(let q=0;q<16;q++){const w=q/15;if(w>run)break;const x=390+430*w,y=95*Math.sin(w*5+.4),k=(.75+.75*w)*cl((run-w)*9+.25);put('mare',x,y,1+q*.25,k,LAVA[q%2]);glow(1,LAVA[0],.6+.2*Math.sin(i*.4+q));if(q%2)put('flamme_sol',x+20*Math.sin(q),y+50*Math.cos(q*2),4,(.7+.22*Math.sin(i*.8+q*2))*k,LAVA[2]);} }
  if(s===4){ const [bx,by]=f.b; if(f.r>0){ball.visible=true;ball.scale.setScalar(f.r*.01*pop((i-10)/8));ball.position.set(-by*.01,f.r*.01,bx*.01);ball.quaternion.set(...f.a[0].q);
      for(let q=1;q<7;q++){const F=d.frames[Math.max(n-q*2,n-i)];if(F.r>0)put('fumee',F.b[0]-30,F.b[1]+(q%2?18:-18),20+4*q,.42*(1-q/7),'#e8b888');}}
    const u=i-86;if(u>=0&&u<16){const w=1-(1-u/16)**2;put('onde',bx,by,4,.6+3.6*w,'#f3d9a8');for(let k=0;k<16;k++){const a=k*.393;put('fumee',bx+Math.cos(a)*(60+320*w),by+Math.sin(a)*(60+320*w),30+50*w,.7*(1-u/16),'#e8b888');put('boule',bx+Math.cos(a+.2)*(60+430*w),by+Math.sin(a+.2)*(60+430*w),60+330*w-380*w*w,.22*(1-u/18),'#a81e18');}} }
  if(s===6){ const g=pop((i-14)/9),w=h.w*Math.PI/180; if(i>=14){for(const [a,b2,k] of [[0,0,.85],[55,28,.62],[55,-28,.62],[-58,30,.66],[-58,-30,.66]]){put('nuage_orage',h.x+a*Math.cos(w)-b2*Math.sin(w),h.y+a*Math.sin(w)+b2*Math.cos(w),h.z-26+4*Math.sin(i*.4+a),k*g,'#a9bbea',-w);glow(1,'#5f78c0',.12);}
      for(let q=1;q<9;q++){const F=d.frames[Math.max(n-q*2,n-i+16)].a[0];if(i-q*2>16){put('boule',F.x-50,F.y+26*Math.sin(q*2.3+i),20+8*rnd(q),.17*(1-q/9),'#cfe0ff');if(q%2)put('miette',F.x-60,F.y+34*Math.cos(q*3+i),14,.4*(1-q/9),'#2a8cf0');}}
      if(i%14<5&&i>26)bolt([h.x-40,h.y,h.z-30],[h.x-150,h.y+50*Math.sin(i),4],i>>1,.028);} }
  if(s===7){ const e=foes[0]; lamp.color.set('#ff9a3a');lamp.position.set(-e.y*.01,e.z*.01+1.5,e.x*.01);lamp.intensity=6+2*Math.sin(i*.8);
    const o=cl((i-82)/8); if(i>=58){trap.visible=true;const u=cl((i-58)/22);trap.position.y=-.2+.2*u;lid.rotation.x=-1.95*pop(o)*(o>0);hole.visible=o>0;}
    if(i>=58&&i<84)for(let q=0;q<12;q++){const u=((i*.07)+q/12)%1,a=q*2.4;put('miette',330+Math.cos(a)*(50+110*u),Math.sin(a)*(50+110*u),20+190*u-210*u*u,.38*(1-u*.5),'#c9834c');}
    if(i>=30&&i<37||i>=58&&i<80)put('eclat',e.x,e.y,e.z+135,.42,'#ffd52a'); if(o>0){lamp.position.set(0,1.3,3.3);lamp.intensity=40*o;for(let q=0;q<16;q++){const u=((i-82)*.035+q/16)%1,a=q*2.4;put('miette',330+Math.cos(a)*45*(1+u),Math.sin(a)*45*(1+u),15+190*u,.4*(1-u),'#ffc940');glow(1,'#ffb020',.9);}} }
  if(s===5){ if(i>=10&&i<46)for(let q=0;q<18;q++){const u=((i*.05)+q/18)%1,a=q*.7+i*.12,R=240*(1-u);put('boule',130+Math.cos(a)*R,Math.sin(a)*R,20+260*u,.15,'#5dff9a');glow(1,'#2bff7a',1);}
    for(const q of [71,107]){const u=i-q;if(u>=0&&u<14){const w=1-(1-u/14)**2;put('onde',560,q===71?-120:160,4,.6+3.6*w,'#7dffb0');for(let k=0;k<10;k++){const a=k*.628;put('fumee',560+Math.cos(a)*330*w,(q===71?-120:160)+Math.sin(a)*330*w,30,.7*(1-u/14),'#e8b888');}}} }
  return f; }
function draw(x,y,w,h,el,az,dist,z,up=.9){ cam.position.set(Math.sin(az)*Math.cos(el)*dist,up+Math.sin(el)*dist,z+Math.cos(az)*Math.cos(el)*dist); cam.lookAt(0,up,z); cam.aspect=w/h; cam.updateProjectionMatrix(); const H=r.domElement.height; r.setViewport(x,H-y-h,w,h); r.setScissor(x,H-y-h,w,h); r.setScissorTest(true); r.render(S,cam); }
const CAM=[[.62,13.4,2,.7],[.72,14.6,2.1,.5],[.5,19,1.6,1.7],[.55,18.5,2.4,1.4],[.62,14.5,.6,.9],[.5,20.5,2.4,2.3],[.5,15,0,1],[.62,12.5,1.6,.8]];
window.film=async i=>{ const f=await show(D[0],i),c=f.cam?[f.cam[0],f.cam[1],f.cam[2],f.cam[3]]:CAM[f.s],q=f.s===4&&f.i>=86&&f.i<95?f.i-86:undefined; draw(0,0,innerWidth,innerHeight,c[0],AZ-.1,c[1],f.s===6?f.a[0].x*.01+1.2:f.s===4?-1.6+.0062*(Math.min(f.b[0],430)+480):c[2],c[3]+(q===undefined?0:.22*Math.sin(q*2.4)*(1-q/9))); return f; };
window.grab=q=>r.domElement.toDataURL('image/jpeg',q); window.ready=1;
</script></body>`;
const srv = http.createServer((q, s) => {
  const u = q.url.split('?')[0]; if (u === '/') { s.setHeader('content-type', 'text/html'); return s.end(html); }
  const f = /^\/f\d+$/.test(u) ? files[+u.slice(2)] : u.startsWith('/art/') ? path.join(art, u.slice(5)) : path.join(three, u.slice(7));
  if (!fs.existsSync(f)) { s.statusCode = 404; return s.end(); }
  s.setHeader('content-type', f.endsWith('.js') ? 'text/javascript' : f.endsWith('.png') ? 'image/png' : 'application/octet-stream'); fs.createReadStream(f).pipe(s);
}).listen(0, async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage({ viewport: { width: 800, height: 450 } });
  p.on('pageerror', e => console.error(e)); await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 60000 });
  const shot = async () => Buffer.from((await p.evaluate('grab(.92)')).split(',')[1], 'base64');
  await p.evaluate('size(800,450)'); const n = await p.evaluate('count()');
  if (mode === 'image') for (const i of only) { await p.evaluate(i => film(i).then(() => 0), +i); fs.writeFileSync(out + '-' + i + '.jpg', await shot()); }
  else if (mode === 'planches') for (const s of only) for (let k = 0; k < 48; k++) { const i = s * 120 + Math.floor(k * 2.5); await p.evaluate(i => film(i).then(() => 0), i); fs.writeFileSync(path.join(out, String(i).padStart(4, '0') + '.jpg'), await shot()); }
  else for (let i = +(only[0] || 0); i < Math.min(n, +(only[1] || n)); i++) { await p.evaluate(i => film(i).then(() => 0), i); fs.writeFileSync(path.join(out, String(i).padStart(4, '0') + '.jpg'), await shot()); }
  await b.close(); srv.close();
});
