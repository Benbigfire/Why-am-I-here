const {chromium}=require('playwright');const fs=require('fs');
const F=[['WAIH-Maternelle','Maternelle','4 ou 5 ans, au feutre','#c8321f'],['WAIH-Boudins','Boudins','des lettres roulées en pâte','#e0662a']];
(async()=>{const b=await chromium.launch();const p=await b.newPage({viewport:{width:1280,height:400},deviceScaleFactor:+(process.argv[2]||1)});
for(const [f,t,s,c] of F){const d=fs.readFileSync('out/'+f+'.ttf').toString('base64');
await p.setContent(`<style>@font-face{font-family:K;src:url(data:font/ttf;base64,${d})}*{box-sizing:border-box}body{margin:0;background:#fbf7ec;color:#262320;font-family:K;padding:44px 56px}
h1{font-weight:400;font-size:96px;line-height:1.1;margin:0;color:${c}}.s{font-size:30px;margin:0 0 22px}.g{font-size:58px;line-height:1.2;margin:0 0 22px}.a{font-size:34px;line-height:1.36;margin:0 0 24px}
.j{background:#262320;color:#fbf7ec;border-radius:14px;padding:16px 24px;font-size:24px;line-height:1.35}</style>
<h1>${t.replace(/^\d. /,'')}</h1><p class=s>${s}</p><p class=g>Pourquoi je suis ici\u00a0?<br>Bienvenue à Chicout Town !</p>
<p class=a>ABCDEFGHIJKLMNOPQRSTUVWXYZ<br>abcdefghijklmnopqrstuvwxyz<br>0123456789 $ % &amp; @ # + = ( ) « » ♥ ★ →<br>é è ê ë à â ç ù û î ï ô œ É È Ê À Ç Œ<br>elle appelle, ananas, attrapée, 1000, sss 333<br>AVATAR, Tour, LYNX, L'AVION, Ø ø ½ ² §</p>
<div class=j>« Hé, l'étranger ! Mon frère a caché 25 $ dans l'église, derrière le piano. Où est passé le garçon\u00a0? »</div>`);
await p.evaluate(()=>document.fonts.ready);await p.screenshot({fullPage:true,path:'out/'+f+'.png'});}
await b.close()})()
