// Browser preview of the SDL rules. The handheld implementation is in src/mine.c.
(function(root) {
const radii=[7,13,10,8,9,9], masses=[.7,3,5,.6,1.8,1.2];
const K={SMALL:0,LARGE:1,ROCK:2,GEM:3,BAG:4,TNT:5},LIMIT=1.43;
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
  return along>0&&along<len2&&cross*cross<16*16*len2;
}
function start(m) {
  m.phase='play';m.hook='aim';m.angle=-1.3;m.swing=1;m.rope=8;m.cargo=-1;
  m.earned=0;m.target=650+120*(Math.min(m.level,10)-1);m.time=60+2*(Math.min(m.level,9)-1)+m.timeBonus;
  m.timeBonus=0;m.notice=m.blast=m.restock=0;
  const slots=[0,2,4,6,...Array.from({length:28},(_,i)=>i).filter(i=>![0,2,4,6].includes(i))];
  for(let i=27;i>4;i--){const j=rand(m,4,i);[slots[i],slots[j]]=[slots[j],slots[i]]}
  m.objects=[];
  const ranges=[[55,95],[190,300],[15,45],[180,260],[35,250],[0,0]];
  for(let i=0;i<4;i++){
    const k=i===2?3:1,value=Math.max(rand(m,...ranges[k]),Math.ceil(m.target/4));
    m.objects.push({x:23+i*90,y:77,kind:k,radius:radii[k],mass:masses[k],value,active:true});
  }
  const candidates=[];
  for(let i=4;i<28;i++){
    const slot=slots[i];
    const x=23+(slot%7)*45+rand(m,-3,3),y=77+Math.floor(slot/7)*46+rand(m,-3,3);
    if(!m.objects.slice(0,4).some(o=>blocksSafeDeposit(x,y,o)))candidates.push({x,y});
  }
  const extra=Math.min(15-Math.floor((Math.min(m.level,21)-1)/2),candidates.length);
  let rocks=Math.floor((extra*2+2)/5);
  for(let i=0;i<extra;i++){
    let k;
    if(rand(m,0,extra-i-1)<rocks){k=2;rocks--}
    else {const roll=rand(m,0,99);k=roll<50?0:roll<73?1:roll<87?3:roll<96?4:5}
    const {x,y}=candidates[i],value=k===5?0:rand(m,...ranges[k]);
    m.objects.push({x,y,kind:k,radius:radii[k],mass:masses[k],value,active:true});
  }
}
function ensureSupply(m){
  let available=m.earned;
  for(let i=0;i<4;i++)if(m.objects[i].active)available+=m.objects[i].value;
  if(available>=m.target)return;
  for(let i=0;i<4;i++)if(!m.objects[i].active){
    m.objects[i]={x:23+i*90,y:77,kind:3,radius:8,mass:.6,value:m.target-available,active:true};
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
    m.rope+=145*dt;const [x,y]=tip(m);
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
    const speed=m.cargo>=0?110*(1+.20*m.strength)/(1+.55*mass):150;
    m.rope-=speed*dt;
    if(m.rope<=8){
      m.rope=8;m.hook='aim';
      if(m.cargo>=0){
        const o=m.objects[m.cargo];m.cash+=o.value;m.earned+=o.value;m.total+=o.value;
        m.lastValue=o.value;m.notice=.8;o.active=false;m.cargo=-1;m.events|=4;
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
function price(m,p){return p===0?150+80*m.strength:p===1?65:90}
function buy(m,p){
  const cost=price(m,p);
  if(m.phase!=='shop'||p<0||p>2||m.cash<cost||(p===0&&m.strength>=3)||
     (p===1&&m.dynamite>=9)||(p===2&&m.timeBonus>=15)){m.events|=128;return false}
  m.cash-=cost;if(p===0)m.strength++;if(p===1)m.dynamite++;if(p===2)m.timeBonus+=5;
  m.events|=64;return true;
}
function next(m){if(m.phase==='shop'){m.level=Math.min(2147483647,m.level+1);start(m)}}
function events(m){const e=m.events;m.events=0;return e}
const api={K,create,start,tip,fire,dynamite,update,pause,price,buy,next,events};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.GoldCore=api;
})(globalThis);
