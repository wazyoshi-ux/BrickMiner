(() => {
const C=GoldCore, canvas=document.getElementById('game'), ctx=canvas.getContext('2d');
const bg=document.createElement('canvas'); bg.width=320; bg.height=240;
const b=bg.getContext('2d'), img=b.createImageData(320,240);
let bgLevel=-1;
function hash2(x,y){
  let h=(Math.imul(x,374761393)+Math.imul(y,668265263))>>>0;
  h=Math.imul(h^(h>>>13),1274126177)>>>0;return (h^(h>>>16))>>>0;
}
function buildBg(level){
  const {sunY,moonY,dim,stars}=C.skyState(level);
  const pts=Array.from({length:stars},(_,i)=>[6+hash2(i,101)%308,3+hash2(i,211)%30]);
  const blue=1+.30*(1-dim);
  const dimCol=c=>[Math.min(255,Math.trunc(c[0]*dim)),Math.min(255,Math.trunc(c[1]*dim)),Math.min(255,Math.trunc(c[2]*dim*blue))];
  for(let y=0;y<240;y++)for(let x=0;x<320;x++){
    const h=hash2(x,y),n=h%7-3;let col=null;
    if(y<55){
      for(let i=0;i<pts.length;i++)if(x===pts[i][0]&&y===pts[i][1]){col=i%3?[230,235,255]:[255,240,185];break}
      if(!col){
        const my=Math.trunc(moonY);
        if(moonY<55&&(x-279)**2+(y-my+2)**2>64&&(x-275)**2+(y-my)**2<81)col=[236,232,208];
        else if(sunY<55&&(x-275)**2+(y-Math.trunc(sunY))**2<100)col=[250,190+h%3*4,95];
        else if(y>=48+Math.trunc(3*Math.sin(x*.063+2)))col=dimCol([79+n,66+n,52+n]);
        else if(y>=39+Math.trunc(4*Math.sin(x*.043)+3*Math.sin(x*.082)))col=dimCol([113+n,83+n,60+n]);
        else {let d=y-18;col=dimCol([53+d*2+n,63+d+n,70+Math.trunc(d/2)+n])}
      }
    }else{
      const surface=55+Math.trunc(2*Math.sin(x*.055));
      if(y<surface+3)col=dimCol([111+n,77+n,43+n]);
      else if(y<surface+6)col=dimCol([72+n,48+n,34+n]);
      else{
        const depth=y-55,w=Math.trunc(4*Math.sin(x*.038+y*.025)+2*Math.sin(x*.08));
        const band=(y+w)%24;let tint=(Math.trunc((y+w)/24)&1)?5:-4;
        if(band===0||band===1)tint-=13;if(h%103<3)tint+=15;
        col=h%151===0?dimCol([151,98,50]):dimCol([82-Math.trunc(depth/9)+tint+n,53-Math.trunc(depth/13)+Math.trunc(tint/2)+n,37-Math.trunc(depth/20)+n]);
      }
    }
    const i=(y*320+x)*4;img.data.set([...col,255],i);
  }
  b.putImageData(img,0,0);bgLevel=level;
}
const SPR=48,SH=24;
const spr=new Array(SPR*SPR).fill(null);
let offOx=0,offOy=0,offOn=false;
function box(x,y,w,h,c){
  x=Math.trunc(x);y=Math.trunc(y);w=Math.trunc(w);h=Math.trunc(h);
  if(offOn){
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
      const sx=x+i+offOx,sy=y+j+offOy;
      if(sx>=0&&sx<SPR&&sy>=0&&sy<SPR)spr[sy*SPR+sx]=c;
    }
    return;
  }
  ctx.fillStyle=c;ctx.fillRect(x,y,w,h);
}
function objectRot(k,x,y,r,angle){
  x=Math.trunc(x);y=Math.trunc(y);
  spr.fill(null);offOx=SH-x;offOy=SH-y;offOn=true;
  object(k,x,y,r);
  offOn=false;
  const co=Math.cos(angle),si=Math.sin(angle);let last=null;
  for(let dy=-SH;dy<SH;dy++)for(let dx=-SH;dx<SH;dx++){
    const sx=Math.round(dx*co+dy*si),sy=Math.round(-dx*si+dy*co);
    if(sx<-SH||sx>=SH||sy<-SH||sy>=SH)continue;
    const col=spr[(sy+SH)*SPR+(sx+SH)];
    if(col){if(col!==last){ctx.fillStyle=col;last=col}ctx.fillRect(x+dx,y+dy,1,1)}
  }
}
function line(x,y,X,Y,c){x=Math.trunc(x);y=Math.trunc(y);X=Math.trunc(X);Y=Math.trunc(Y);
  const dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1;let e=dx+dy;
  for(;;){box(x,y,1,1,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx}if(z<=dx){e+=dx;y+=sy}}
}
function disc(x,y,r,c){for(let j=-r;j<=r;j++){let w=Math.floor(Math.sqrt(r*r-j*j));box(x-w,y+j,2*w+1,1,c)}}
function poly(x,y,r,pts,c){
  const p=pts.map(([a,b])=>[Math.trunc(x+a*r/10),Math.trunc(y+b*r/10)]);
  const lo=Math.min(...p.map(v=>v[1])),hi=Math.max(...p.map(v=>v[1]));
  for(let y=lo;y<=hi;y++){
    let hits=[];for(let i=0,j=p.length-1;i<p.length;j=i++){
      const [a,b]=p[j],[d,e]=p[i];
      if((b<=y&&e>y)||(e<=y&&b>y))hits.push(a+Math.trunc((y-b)*(d-a)/(e-b)));
    }
    hits.sort((a,b)=>a-b);for(let i=0;i+1<hits.length;i+=2)box(hits[i],y,hits[i+1]-hits[i]+1,1,c);
  }
}
function label(x,y,s,c='#f9d587',size=8,weight='bold'){ctx.fillStyle=c;ctx.font=weight+' '+size+'px monospace';ctx.textBaseline='top';ctx.fillText(s,x,y)}
const nug=[[-10,1],[-8,-5],[-3,-9],[3,-8],[8,-4],[10,2],[6,7],[-1,9],[-8,6]];
const stone=[[-10,1],[-8,-6],[-3,-9],[4,-8],[9,-3],[10,4],[5,9],[-5,8]];
const gems={
  3:[[-9,-3],[-5,-9],[5,-9],[10,-3],[0,10]],
  6:[[-9,-5],[0,-10],[9,-5],[9,5],[0,10],[-9,5]],
  7:[[-6,-10],[6,-10],[10,-6],[10,6],[6,10],[-6,10],[-10,6],[-10,-6]],
  8:[[0,-10],[8,-1],[0,10],[-8,-1]]
};
const bag=[[-5,-6],[5,-6],[8,-1],[9,6],[5,9],[-6,9],[-9,5],[-8,-1]];
function object(k,x,y,r){
  x=Math.trunc(x);y=Math.trunc(y);r=Math.trunc(r);
  if(k===0||k===1){
    poly(x+1,y+2,r,nug,'#2b1e19');poly(x,y,r,nug,'#774619');
    poly(x,y-1,r-1,nug,'#dc9227');poly(x,y-1,r,[[-8,0],[-4,-6],[2,-7],[5,-3],[0,1],[-5,3]],'#ffd354');
    line(x-r/2,y-r/3,x,y-r/2,'#ffef97');
  }else if(k===2){
    poly(x+1,y+2,r,stone,'#271f1d');poly(x,y,r,stone,'#4c4541');
    poly(x,y,r,[[-8,0],[-5,-6],[2,-7],[5,-3],[0,1]],'#857763');
  }else if(k===3||k===6||k===7||k===8){
    const colors={3:['#2f6f8c','#69dedc','#39a1be'],6:['#8f2a37','#ff8f8f','#d3404f'],
      7:['#277043','#90f293','#39ae63'],8:['#653a93','#daa2ff','#9c5bd3']}[k];
    const p=gems[k],shades=[1,1,2,0,2,0,2,1];
    poly(x+1,y+2,r,p,'#252030');poly(x,y,r,p,colors[0]);
    for(let i=0;i<p.length;i++)poly(x,y,r-1,[[0,0],p[i],p[(i+1)%p.length]],colors[shades[i]]);
    box(x-r/2,y-r/2,2,2,'#d3ffec');
  }else if(k===9){
    const half=r,off=Math.trunc(r/2),rr=Math.trunc(r/3);
    box(x-half+1,y+1,2*half+1,3,'#30231d');
    disc(x-half+1,y-off+2,rr,'#30231d');disc(x-half+1,y+off+2,rr,'#30231d');
    disc(x+half+1,y-off+2,rr,'#30231d');disc(x+half+1,y+off+2,rr,'#30231d');
    box(x-half,y-1,2*half+1,3,'#d6c7a3');
    disc(x-half,y-off,rr,'#d6c7a3');disc(x-half,y+off,rr,'#d6c7a3');
    disc(x+half,y-off,rr,'#d6c7a3');disc(x+half,y+off,rr,'#d6c7a3');
    line(x-half+2,y-1,x+half-2,y-1,'#f5ebcd');
    box(x-half-1,y-off-2,1,1,'#f5ebcd');box(x+half-1,y-off-2,1,1,'#f5ebcd');
  }else if(k===10){
    disc(x+1,y-1,r,'#372a22');box(x-5,y+2,11,8,'#372a22');
    disc(x,y-3,r-2,'#c6b58f');box(x-4,y+1,9,7,'#c6b58f');
    disc(x-3,y-2,2,'#372a22');disc(x+4,y-2,2,'#372a22');
    box(x,y+1,2,2,'#372a22');line(x-3,y+5,x+4,y+5,'#372a22');
    box(x-1,y+5,1,3,'#372a22');box(x+2,y+5,1,3,'#372a22');
    line(x-5,y-6,x-2,y-8,'#eadbb3');
  }else if(k===4){
    poly(x+1,y+2,r,bag,'#2a1d19');poly(x,y,r,bag,'#9e6632');
    poly(x,y,r,[[-5,-4],[2,-5],[5,1],[4,6],[-5,7],[-7,3]],'#d3964b');
    box(x-4,y-r,8,3,'#c68946');label(x-2,y-2,'$','#59361d');
  }else if(k===11){
    poly(x+1,y+2,r,bag,'#2a1d19');poly(x,y,r,bag,'#5c4778');
    poly(x,y,r,[[-5,-4],[2,-5],[5,1],[4,6],[-5,7],[-7,3]],'#876ca6');
    box(x-4,y-r,8,3,'#785f94');box(x-4,y-5,8,2,'#372850');
    box(x-2,y-3,5,1,'#ffe278');box(x+2,y-2,1,2,'#ffe278');
    box(x,y,2,1,'#ffe278');box(x,y+1,1,1,'#ffe278');box(x,y+3,1,1,'#ffe278');
  }else{
    box(x-r/2-1,y-r+1,r+3,2*r,'#311f1a');box(x-r/2,y-r+2,r+1,2*r-2,'#b33726');
    box(x-r/2+1,y-r+3,2,2*r-4,'#f05f37');box(x-r/2,y-3,r+1,4,'#ecb452');
    line(x,y-r+1,x+3,y-r-3,'#5e3f23');box(x+3,y-r-4,2,2,'#ffd45b');
  }
}
function draw(m,heading,sub,items,sel){
  if(m.level!==bgLevel)buildBg(m.level);
  ctx.drawImage(bg,0,0);
  m.objects.forEach((o,i)=>{if(o.active&&i!==m.cargo)objectRot(o.kind,o.x,o.y,o.radius,o.angle||0)});
  const [fx,fy]=C.tip(m),x=Math.trunc(fx),y=Math.trunc(fy);
  if(m.cargo>=0){
    const o=m.objects[m.cargo];
    const cx=fx+Math.sin(m.angle)*(o.radius+3),cy=fy+Math.cos(m.angle)*(o.radius+3);
    objectRot(o.kind,cx,cy,o.radius,o.angle||0);
  }
  line(160,45,x,y,'#231d19');line(161,45,x+1,y,'#ae9160');
  function hookPoint(a,b){return [fx+Math.cos(m.angle)*a+Math.sin(m.angle)*b,fy-Math.sin(m.angle)*a+Math.cos(m.angle)*b]}
  function hookLine(a,b,c,d,color){line(...hookPoint(a,b),...hookPoint(c,d),color)}
  for(const s of [-1,1]){
    hookLine(s*4,2,s*7,7,'#231d19');hookLine(s*7,7,s*3,10,'#231d19');
    hookLine(s*4,2,s*6,7,'#c4ba99');
  }
  box(x-2,y-2,5,5,'#3b3127');box(x-1,y-2,3,2,'#d1b880');
  box(0,51,320,2,'#261e19');box(0,49,320,2,'#5e5b4d');
  for(let j=5;j<320;j+=14)box(j,52,7,2,'#854e22');
  box(33,42,43,6,'#261e19');box(35,39,39,7,'#854e22');box(35,39,39,2,'#c98637');
  for(const j of [42,66]){disc(j,48,4,'#261e19');disc(j,48,2,'#5e5b4d')}
  box(144,38,5,16,'#854e22');box(171,38,5,16,'#854e22');box(140,36,40,4,'#c98637');
  for(const [r,c] of [[9,'#261e19'],[7,'#5e5b4d'],[5,'#c98637'],[2,'#261e19']])disc(160,45,r,c);
  if(m.blast>0){const t=1-m.blast/.65;
    disc(m.blastX,m.blastY,Math.trunc(4+10*t),'#dc5323');disc(m.blastX,m.blastY,Math.trunc(2+6*t),'#ffc949');
    for(let i=0;i<22;i++){let a=i*2.39996,d=(9+i%5*4)*t;
      box(m.blastX+Math.cos(a)*d,m.blastY+Math.sin(a)*d+8*t*t,2,2,'#ffac36')}
  }
  if(m.restock>0)label(110,29,'SUPPLY RESTORED');
  else if(m.notice>0)label(127,30-(.8-m.notice)*12,'+$'+m.lastValue);
  box(0,0,320,18,'#201d19');box(0,17,320,1,'#a96f31');
  function compact(value,limit){
    if(value<limit)return String(value);
    let unit=0;value=Math.floor(value/1000);
    while(value>=1000&&unit<5){value=Math.floor(value/1000);unit++}
    return value+'KMBTQE'[unit];
  }
  const fields=[['LV',compact(m.level,1000)],['GOAL',m.target],['EARN',m.earned],
    ['TIME',Math.ceil(m.time)],['SCORE',compact(m.total,100000)],['TNT',m.dynamite]];
  const offsets=[18,30,30,30,36,24];
  [4,48,106,164,214,282].forEach((x,i)=>{
    if(i)box(x-2,3,1,11,'#55412b');
    label(x,5,fields[i][0],'#b4976e',7,'normal');
    label(x+offsets[i],5,String(fields[i][1]),i===3&&m.time<=10?'#ff6646':'#ebcc97',8,'normal');
  });
  if(heading){
    box(0,0,320,240,'rgba(20,16,12,.69)');
    const height=67+items.length*18,foot='A SELECT  B BACK';
    const maxw=Math.max(heading.length*9,sub.length*5,foot.length*5,...items.map(v=>v.length*5+4));
    const w=Math.min(296,Math.max(140,maxw+28)),left=Math.trunc((320-w)/2);
    box(left,32,w,height,'#2e1f16');box(left+2,34,w-4,height-4,'#9d642e');
    box(left+4,36,w-8,height-8,'#39271b');box(left+8,38,w-16,1,'#e0a148');
    label(left+14,44,heading,'#ffd164',14);label(left+14,64,sub,'#d9b376');
    items.forEach((v,i)=>{let y=79+i*18;if(i===sel){box(left+10,y,w-20,16,'#694622');box(left+10,y,3,16,'#ffc54a')}
      label(left+20,y+4,v,i===sel?'#ffe596':'#d7be91')});
    label(left+14,81+items.length*18,foot,'#b89767');
  }
}
let m,sel=0,best=0,sound=true,music=true;
try{best=Number(localStorage.getItem('gold-best'))||0;sound=localStorage.getItem('gold-sound')!=='0';music=localStorage.getItem('gold-music')!=='0'}catch{}
const track=new Audio('assets/sounds/music.wav');track.loop=true;track.volume=.45;
function audioUnlock(){if(music)track.play().catch(()=>{});else track.pause()}
const sounds=['shot','grab','cash','blast','round','lost','buy','denied'];
const clips=sounds.map(s=>new Audio('assets/sounds/'+s+'.wav'));
function effect(i){if(sound){const a=clips[i].cloneNode();a.volume=.8;a.play().catch(()=>{})}}
const reelAudio=new Audio('assets/sounds/reel.wav');reelAudio.loop=true;reelAudio.volume=.65;
function reel(on){
  if(sound&&on){if(reelAudio.paused)reelAudio.play().catch(()=>{})}
  else reelAudio.pause();
}
function title(){m=C.create(Date.now());C.start(m);m.phase='title';sel=0}
function start(){m=C.create(Date.now());C.start(m);sel=0;effect(4)}
function count(){return m.phase==='shop'?5:['title','pause'].includes(m.phase)?4:2}
function back(){if(m.phase==='play'||m.phase==='pause'){C.pause(m);sel=0}else if(m.phase!=='title')title()}
function confirm(){
  if(m.phase==='play'){C.fire(m);return}
  if(m.phase==='title'||m.phase==='pause'){
    if(sel===0){if(m.phase==='title')start();else{C.pause(m);sel=0}}
    else if(sel===1||sel===2){
      if(sel===1)sound=!sound;else music=!music;
      try{localStorage.setItem('gold-sound',+sound);localStorage.setItem('gold-music',+music)}catch{}
      audioUnlock();effect(6);
    }else if(m.phase==='title'){
      if(document.fullscreenElement)document.exitFullscreen().catch(()=>{});
      else if(canvas.requestFullscreen)canvas.requestFullscreen().catch(()=>{});
    }else title();
  }else if(m.phase==='shop'){
    if(sel===0){C.next(m);sel=0;effect(4)}
    else if(sel<4)C.buy(m,sel-1);else title();
  }else if(sel===0)start();else title();
}
function input(k){
  audioUnlock();
  if(k==='up'||k==='down'){
    if(m.phase==='play'){if(k==='down')C.fire(m)}
    else sel=(sel+count()+(k==='up'?-1:1))%count()
  }
  else if(k==='a')confirm();
  else if(k==='b'){if(m.phase==='play')C.dynamite(m);else back()}
  else if(k==='pause')back();
}
document.querySelectorAll('[data-key]').forEach(el=>el.addEventListener('click',()=>input(el.dataset.key)));
document.addEventListener('keydown',e=>{
  const keys={ArrowUp:'up',w:'up',ArrowDown:'down',s:'down',Enter:'a',' ':'a',x:'b',b:'b',Escape:'pause',p:'pause'};
  if(keys[e.key]){e.preventDefault();if(!e.repeat)input(keys[e.key])}
});
function menu(){
  if(m.phase==='play')return [null,null,null];
  if(m.phase==='title'||m.phase==='pause')return [m.phase==='title'?'GOLD MINER':'PAUSED',
    m.phase==='title'?'BEST $'+best+'  A TO START':'ROUND '+m.level,
    [m.phase==='title'?'START':'RESUME','SOUND '+(sound?'ON':'OFF'),'MUSIC '+(music?'ON':'OFF'),m.phase==='title'?'FULLSCREEN':'TITLE']];
  if(m.phase==='shop'){
    const s=C.SHOP;
    return ['SUPPLY SHOP','CASH $'+m.cash+'  NEXT ROUND',
      ['NEXT LEVEL',
       m.strength>=s.powerMax?'POWER MAX':'POWER $'+C.price(m,0)+' '+(s.powerMax-m.strength),
       m.dynamite>=s.tntMax?'TNT MAX':'TNT $'+C.price(m,1)+' '+(s.tntMax-m.dynamite),
       m.timeBonus>=s.timeStep*s.timeMax?'TIME MAX':'TIME +'+s.timeStep+' $'+C.price(m,2)+' '+(s.timeMax-m.timeBonus/s.timeStep),
       'TITLE']];
  }
  return ['GAME OVER','SCORE '+m.total+'  BEST '+best,['RETRY','TITLE']];
}
title();let last=performance.now(),phase=m.phase;
function frame(now){
  const dt=Math.min(.1,(now-last)/1000);last=now;C.update(m,dt);
  reel(m.phase==='play'&&m.hook==='retract');
  if(m.phase!==phase){sel=0;phase=m.phase}
  const ev=C.events(m);
  if(ev&4){if(m.total>best){best=m.total;try{localStorage.setItem('gold-best',best)}catch{}}}
  const order=[[8,3],[32,5],[16,4],[4,2],[2,1],[1,0],[64,6],[128,7]];
  for(const [bit,i] of order)if(ev&bit){effect(i);break}
  draw(m,...menu(),sel);requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
})();
