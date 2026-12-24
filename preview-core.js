// Browser preview of the SDL rules. The handheld implementation is in src/mine.c.
(function(root) {
const goldR=[6,8,10,12,14],goldM=[.45,.75,1.25,2.1,3.2];
const rockR=[5,7,9,11,13],rockM=[.9,1.5,2.5,3.8,5.5];
const goldLo=[45,75,125,200,300],goldHi=[75,120,190,290,400];
const rockLo=[10,15,20,30,40],rockHi=[20,30,40,50,65];
const K={SMALL:0,LARGE:1,ROCK:2,GEM:3,BAG:4,TNT:5,RED_GEM:6,GREEN_GEM:7,PURPLE_GEM:8,BONE:9,SKULL:10,QUESTION_BAG:11},LIMIT=1.43;
const gemKinds=[K.GEM,K.RED_GEM,K.GREEN_GEM,K.PURPLE_GEM];
const SHOP={powerPrice:5000,powerMax:10,timePrice:1000,timeStep:5,tntPrice:2000};
const SKY_STARS=36;
function skyState(level){
  /* 40-level seamless cycle: sunset -> moonrise -> moonset -> sunrise. */
  const c=(level-1)%40+1;
  let sunY=32,moonY=70,dim=1,stars=0;
  if(c<=10){const t=c/10;sunY=32+45*t;dim=1-.70*t}
  else if(c<=20){const t=(c-10)/10;sunY=77;moonY=60-32*t;dim=.30;stars=Math.round(SKY_STARS*t)}
  else if(c<=30){const t=(c-20)/10;sunY=77;moonY=28+32*t;dim=.30;stars=Math.round(SKY_STARS*(1-t))}
  else {const t=(c-30)/10;sunY=77-45*t;dim=.30+.70*t}
  return {sunY,moonY,dim,stars};
}
function create(seed=1) {
  return {phase:'title',hook:'aim',rng:(seed>>>0)||1,level:1,cash:0,earned:0,total:0,
    strength:0,dynamite:2,timeBonus:0,cargo:-1,objects:[],events:0,
    angle:0,swing:1,rope:8,time:0,target:400,notice:0,blast:0,restock:0};
}
function rand(m,lo,hi) {
  let x=m.rng; x^=x<<13;x^=x>>>17;x^=x<<5;m.rng=x>>>0;
  return lo+m.rng%(hi-lo+1);
}
function blocksSafeDeposit(x,y,deposit) {
  const dx=deposit.x-160,dy=deposit.y-48,cx=x-160,cy=y-48;
  const len2=dx*dx+dy*dy,along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
  return along>0&&along<len2&&cross*cross<17*17*len2;
}
const angleOf=m=>rand(m,0,359)*Math.PI/180;
function mineral(m,k,safe=false){
  let payload=0;
  if(k===K.SMALL||k===K.ROCK){
    let tier;
    if(safe)tier=rand(m,1,2);
    else {
      const roll=rand(m,0,99);
      tier=k===K.ROCK?(roll<24?0:roll<60?1:roll<89?2:roll<98?3:4)
        :(roll<24?0:roll<59?1:roll<86?2:roll<97?3:4);
    }
    if(k===K.ROCK)return {kind:k,radius:rockR[tier],mass:rockM[tier],
      value:rand(m,rockLo[tier],rockHi[tier]),active:true,payload,angle:angleOf(m)};
    return {kind:tier>=2?K.LARGE:K.SMALL,radius:goldR[tier],mass:goldM[tier],
      value:rand(m,goldLo[tier],goldHi[tier]),active:true,payload,angle:angleOf(m)};
  }
  if(k===K.QUESTION_BAG){
    const roll=rand(m,0,99);
    payload=roll<60?1:roll<80?2:0;
    return {kind:k,radius:9,mass:.4+rand(m,0,100)*.024,
      value:payload===1?rand(m,150,1200):0,active:true,payload,angle:angleOf(m)};
  }
  const gem=gemKinds.includes(k);
  const value=gem?rand(m,450,800):k===K.BAG?rand(m,35,250):
    (k===K.BONE||k===K.SKULL)?50:0;
  return {kind:k,radius:gem?8:k===K.BONE?6:k===K.SKULL?10:9,mass:gem?.6:k===K.BONE?.5:k===K.SKULL?1.6:k===K.BAG?1.8:1.2,value,active:true,payload,angle:angleOf(m)};
}
function start(m) {
  m.phase='play';m.hook='aim';m.angle=-1.3;m.swing=1;m.rope=8;m.cargo=-1;
  m.earned=0;m.target=1000+180*(Math.min(m.level,11)-1);m.time=42+(Math.min(m.level,20)-1)+m.timeBonus;
  m.timeBonus=0;m.notice=m.blast=m.restock=0;
  const slots=[0,2,4,6,...Array.from({length:28},(_,i)=>i).filter(i=>![0,2,4,6].includes(i))];
  for(let i=27;i>4;i--){const j=rand(m,4,i);[slots[i],slots[j]]=[slots[j],slots[i]]}
  m.objects=[];
  for(let i=0;i<4;i++){
    const o=mineral(m,K.SMALL,true);
    o.value=Math.max(o.value,Math.trunc((m.target*3+15)/20));
    m.objects.push({x:23+i*90,y:77,...o});
  }
  const candidates=[];
  for(let i=4;i<28;i++){
    const slot=slots[i];
    const x=23+(slot%7)*45+rand(m,-3,3),y=77+Math.floor(slot/7)*46+rand(m,-3,3);
    if(!m.objects.slice(0,4).some(o=>blocksSafeDeposit(x,y,o)))candidates.push({x,y});
  }
  const extra=Math.min(18-Math.floor((Math.min(m.level,11)-1)/2),candidates.length);
  let gems=Math.min(rand(m,0,6),extra);
  let rocks=Math.min(Math.floor((extra*2+2)/5)+1,extra-gems);
  let bones=Math.min(Math.floor((extra+3)/6),extra-gems-rocks);
  for(let i=0;i<extra;i++){
    let k;
    const category=rand(m,0,extra-i-1);
    if(category<rocks){k=K.ROCK;rocks--}
    else if(category<rocks+gems){k=gemKinds[rand(m,0,3)];gems--}
    else if(category<rocks+gems+bones){k=K.BONE;bones--}
    else {
      const roll=rand(m,0,99);
      k=roll<50?K.SMALL:roll<64?K.BAG:roll<78?K.SKULL:roll<88?K.TNT:K.QUESTION_BAG;
    }
    const {x,y}=candidates[i];
    m.objects.push({x,y,...mineral(m,k)});
  }
  guaranteeValue(m);
}
function guaranteeValue(m){
  /* Keep every level solvable: replace zero-value junk and the low-value
     bones/skulls with gems until the field holds at least 110% of the target.
     Rocks and valuable minerals are left untouched. */
  const need=m.target+Math.trunc(m.target/10);
  let have=m.objects.reduce((a,o)=>a+o.value,0);
  for(let i=4;i<m.objects.length&&have<need;i++){
    const o=m.objects[i];
    if(o.value>0&&o.kind!==K.BONE&&o.kind!==K.SKULL)continue;
    have-=o.value;
    o.kind=gemKinds[rand(m,0,3)];o.radius=8;o.mass=.6;o.payload=0;
    o.value=rand(m,450,800);
    have+=o.value;
  }
}
function ensureSupply(m){
  const minEach=Math.trunc((m.target*3+15)/20);
  let available=m.earned;
  for(let i=0;i<4;i++)if(m.objects[i].active)available+=m.objects[i].value;
  if(available>=minEach*4)return;
  for(let i=0;i<4;i++)if(!m.objects[i].active){
    m.objects[i]={x:23+i*90,y:77,kind:K.LARGE,radius:goldR[2],mass:goldM[2],value:minEach,active:true,payload:0,angle:angleOf(m)};
    m.restock=1.5;return;
  }
}
function tip(m){return [160+Math.sin(m.angle)*m.rope,48+Math.cos(m.angle)*m.rope]}
function fire(m){if(m.phase==='play'&&m.hook==='aim'){m.hook='extend';m.events|=1}}
function dynamite(m){
  if(m.phase!=='play'||m.hook!=='retract'||m.cargo<0||!m.dynamite)return;
  const o=m.objects[m.cargo],[x,y]=tip(m);
  m.blastX=x+Math.sin(m.angle)*(o.radius+3);
  m.blastY=y+Math.cos(m.angle)*(o.radius+3);m.blast=.65;
  o.active=false;m.cargo=-1;m.dynamite--;m.events|=8|256;ensureSupply(m);
}
function tick(m,dt) {
  m.time-=dt;m.notice=Math.max(0,m.notice-dt);m.blast=Math.max(0,m.blast-dt);m.restock=Math.max(0,m.restock-dt);
  if(m.time<=0){m.time=0;m.phase='lost';m.events|=32;return}
  if(m.hook==='aim'){
    m.angle+=m.swing*(.78+.015*(Math.min(m.level,9)-1))*dt;
    if(m.angle>LIMIT){m.angle=LIMIT;m.swing=-1}
    if(m.angle< -LIMIT){m.angle=-LIMIT;m.swing=1}
  } else if(m.hook==='extend'){
    m.rope+=105*dt;const [x,y]=tip(m);
    if(x<5||x>315||y>232){m.hook='retract';return}
    let hit=-1,nearest=1e9;
    m.objects.forEach((o,i)=>{
      const d=(x-o.x)**2+(y-o.y)**2;
      if(o.active&&d<=(o.radius+3)**2&&d<nearest){hit=i;nearest=d}
    });
    if(hit>=0){
      const o=m.objects[hit];
      if(o.kind===5){
        m.blastX=o.x;m.blastY=o.y;m.blast=.65;
        for(const q of m.objects)if((q.x-o.x)**2+(q.y-o.y)**2<=32**2)q.active=false;
        m.cargo=-1;m.hook='retract';m.events|=8;ensureSupply(m);
      } else {m.cargo=hit;m.hook='retract';m.events|=2}
    }
  } else {
    const mass=m.cargo>=0?m.objects[m.cargo].mass:0;
    const speed=m.cargo>=0?80*(1+.12*m.strength)/(1+.55*mass):130;
    m.rope-=speed*dt;
    if(m.rope<=8){
      m.rope=8;m.hook='aim';
      if(m.cargo>=0){
        const o=m.objects[m.cargo];
        if(o.kind===K.QUESTION_BAG&&o.payload===2){
          m.dynamite++;
          m.events|=64;
        }else if(o.value>0){
          m.cash+=o.value;m.earned+=o.value;m.total+=o.value;
          m.lastValue=o.value;m.notice=.8;m.events|=4;
        }
        o.active=false;m.cargo=-1;
        if(m.earned>=m.target){m.phase='shop';m.events|=16}
      }
    }
  }
}
function update(m,dt){
  if(dt<=0||dt>1||m.phase!=='play')return;
  while(dt>0&&m.phase==='play'){const s=Math.min(dt,1/120);tick(m,s);dt-=s}
}
function pause(m){if(m.phase==='play')m.phase='pause';else if(m.phase==='pause')m.phase='play'}
function price(m,p){return p===0?SHOP.powerPrice:p===1?SHOP.tntPrice:SHOP.timePrice}
function buy(m,p){
  const cost=price(m,p);
  if(m.phase!=='shop'||p<0||p>2||m.cash<cost||(p===0&&m.strength>=SHOP.powerMax)){m.events|=128;return false}
  m.cash-=cost;if(p===0)m.strength++;if(p===1)m.dynamite++;if(p===2)m.timeBonus+=SHOP.timeStep;
  m.events|=64;return true;
}
function next(m){if(m.phase==='shop'){m.level=Math.min(2147483647,m.level+1);start(m)}}
function events(m){const e=m.events;m.events=0;return e}
const api={K,SHOP,SKY_STARS,skyState,create,start,tip,fire,dynamite,update,pause,price,buy,next,events};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.GoldCore=api;
})(globalThis);
