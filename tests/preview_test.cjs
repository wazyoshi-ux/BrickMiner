const assert=require('assert'),C=require('../preview-core.js');
const fresh=()=>{const m=C.create(42);C.start(m);C.events(m);return m};
const goldSizes=new Set(),rockSizes=new Set();
let gemsSeen=0,largeSeen=0,mineralsSeen=0;
const gemKinds=[C.K.GEM,C.K.RED_GEM,C.K.GREEN_GEM,C.K.PURPLE_GEM],counts=new Set(),colors=new Set();
let bones=0,skulls=0,bags=0,bagPayloads=new Set(),bagHeavy=0,bagLight=0;
const angleBuckets=new Set();
for(let seed=1;seed<100;seed++){
  const m=C.create(seed);C.start(m);
  assert.equal(m.objects.length,22);assert.equal(m.target,1000);
  assert.equal(m.objects.filter(o=>o.kind===C.K.ROCK).length,8);
  const total=m.objects.reduce((s,o)=>s+o.value,0);
  assert(total>=m.target*1.1);
  const n=m.objects.filter(o=>gemKinds.includes(o.kind)).length;
  assert(n<=6+6);counts.add(n);
  for(const o of m.objects){
    assert(o.angle>=0&&o.angle<2*Math.PI);
    angleBuckets.add(Math.floor(o.angle*180/Math.PI/30));
    if(o.kind===C.K.ROCK){
      assert([5,7,9,11,13].includes(o.radius));rockSizes.add(o.radius);
      mineralsSeen++;if(o.radius>=11)largeSeen++;
    }
    if(o.kind===C.K.SMALL||o.kind===C.K.LARGE){
      assert([6,8,10,12,14].includes(o.radius));goldSizes.add(o.radius);
      mineralsSeen++;if(o.radius>=12)largeSeen++;
    }
    if(gemKinds.includes(o.kind)){gemsSeen++;colors.add(o.kind);assert(o.value>=450&&o.value<=800)}
    if(o.kind===C.K.BONE){bones++;assert.equal(o.value,50);assert.equal(o.radius,6);assert.equal(o.mass,.5)}
    if(o.kind===C.K.SKULL){skulls++;assert.equal(o.value,50);assert.equal(o.radius,10)}
    if(o.kind===C.K.QUESTION_BAG){
      bags++;assert([0,1,2].includes(o.payload));bagPayloads.add(o.payload);
      assert(o.mass>=.4&&o.mass<=2.8);
      if(o.mass>=1.6)bagHeavy++;else bagLight++;
      if(o.payload===1)assert(o.value>=150&&o.value<=1200);else assert.equal(o.value,0);
    }
  }
  m.objects.forEach((a,i)=>m.objects.slice(0,i).forEach(b=>
    assert((a.x-b.x)**2+(a.y-b.y)**2>(a.radius+b.radius)**2)));
  for(let i=0;i<4;i++)for(let j=0;j<m.objects.length;j++)if(i!==j){
    const a=m.objects[i],b=m.objects[j],dx=a.x-160,dy=a.y-48,cx=b.x-160,cy=b.y-48;
    const len=dx*dx+dy*dy,along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
    if(along>0&&along<len)assert(cross*cross>(b.radius+3)**2*len);
  }
}
assert.equal(goldSizes.size,5);assert.equal(rockSizes.size,5);
assert.equal(counts.size,7);assert.equal(colors.size,4);
assert(bones>150&&skulls>0&&bags>0&&bagPayloads.size===3&&bagHeavy>0&&bagLight>0);
assert(gemsSeen>0&&largeSeen*5<mineralsSeen&&angleBuckets.size===12);
function hit(m,k,value){
  m.objects=[{x:160,y:100,kind:k,radius:8,mass:1,value,active:true,payload:0},
    ...Array.from({length:3},()=>({x:0,y:0,kind:3,radius:0,mass:0,value:400,active:true}))];
  m.angle=0;m.rope=48;m.hook='extend';C.update(m,.01);
}
let m=fresh(),t=m.time;C.pause(m);C.update(m,.5);assert.equal(m.time,t);C.pause(m);
C.fire(m);assert.equal(m.hook,'extend');
m=fresh();hit(m,0,80);assert.equal(m.cargo,0);
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.cash,80);assert.equal(m.total,80);
m=fresh();hit(m,C.K.SKULL,50);
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.cash,50);assert.equal(m.earned,50);assert.equal(m.total,50);assert(!m.objects[0].active);
m=fresh();hit(m,C.K.BONE,50);
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.cash,50);assert.equal(m.earned,50);assert(!m.objects[0].active);
m=fresh();hit(m,2,25);m.angle=.7;m.rope=80;
const [tx,ty]=C.tip(m),offset=m.objects[0].radius+3;
C.dynamite(m);assert.equal(m.dynamite,1);assert.equal(m.cash,0);
assert(Math.abs(m.blastX-(tx+Math.sin(.7)*offset))<.01);
assert(Math.abs(m.blastY-(ty+Math.cos(.7)*offset))<.01);
m=fresh();hit(m,5,0);assert(m.blast>0);assert(!m.objects[0].active);
/* Slower loaded retraction at base and max strength. */
m=fresh();hit(m,0,80);
for(let i=0;i<14;i++)C.update(m,.05);
assert.equal(m.cargo,0);assert.equal(m.hook,'retract');
m=fresh();hit(m,0,80);m.strength=C.SHOP.powerMax;
for(let i=0;i<6;i++)C.update(m,.05);
assert.equal(m.cargo,0);assert.equal(m.hook,'retract');
/* Mystery bag: money, one TNT, or empty. */
m=fresh();hit(m,C.K.QUESTION_BAG,500);m.objects[0].payload=1;
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.cash,500);assert.equal(m.dynamite,2);
m=fresh();hit(m,C.K.QUESTION_BAG,0);m.objects[0].payload=2;
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.dynamite,3);assert.equal(m.cash,0);
m=fresh();hit(m,C.K.QUESTION_BAG,0);m.objects[0].payload=0;
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.dynamite,2);assert.equal(m.cash,0);
m=fresh();m.target=80;hit(m,0,80);
for(let i=0;i<100&&m.phase==='play';i++)C.update(m,.05);
assert.equal(m.phase,'shop');assert.equal(C.SHOP.powerPrice,5000);assert.equal(C.SHOP.tntPrice,2000);assert.equal(C.SHOP.timePrice,1000);
m.cash=6000;assert(C.buy(m,0));assert(C.buy(m,2));assert.equal(m.cash,0);
C.next(m);assert.equal(m.level,2);assert.equal(m.time,48);
m.time=.001;C.update(m,.02);assert.equal(m.phase,'lost');
m=fresh();m.phase='shop';m.cash=999;const tnt=m.dynamite;
assert.equal(C.price(m,1),2000);assert(!C.buy(m,1));assert.equal(m.cash,999);
m.cash=2000;assert(C.buy(m,1));assert.equal(m.cash,0);assert.equal(m.dynamite,tnt+1);
m.cash=2000;m.dynamite=20;assert(C.buy(m,1));assert.equal(m.cash,0);assert.equal(m.dynamite,21);
m=fresh();m.phase='shop';m.cash=70000;
for(let i=0;i<10;i++)assert(C.buy(m,0));
for(let i=0;i<20;i++)assert(C.buy(m,2));
assert.equal(m.strength,10);assert.equal(m.timeBonus,100);assert.equal(m.cash,0);
assert.equal(C.SHOP.timeMax,undefined);
m.cash=5000;assert(!C.buy(m,0));assert(C.buy(m,2));assert.equal(m.cash,4000);assert.equal(m.timeBonus,105);
C.next(m);assert.equal(m.strength,10);assert.equal(m.timeBonus,0);assert.equal(m.time,148);
m=fresh();let previous=m.objects.length;
for(let level=2;level<=1000;level++){
  m.phase='shop';C.next(m);
  assert.equal(m.level,level);assert(m.objects.length<=previous&&m.objects.length>=17);
  previous=m.objects.length;
  const safe=m.objects.slice(0,4).reduce((s,o)=>s+o.value,0);
  assert(safe*20>=m.target*3&&safe<m.target);
  for(const o of m.objects.slice(0,4))assert(Math.abs(Math.atan2(o.x-160,o.y-48))<1.43);
}
assert.equal(previous,17);
m=fresh();hit(m,2,25);for(let i=1;i<4;i++)m.objects[i].active=false;
C.dynamite(m);assert(m.objects[0].active&&m.objects[0].kind===C.K.LARGE&&m.objects[0].value>=Math.trunc((m.target*3+15)/20));
assert(m.restock>0&&m.objects[0].angle>=0&&m.objects[0].angle<2*Math.PI);
/* 40-level seamless cycle without static hold: sunset -> moonrise -> moonset -> sunrise. */
const start={sunY:32,moonY:70,dim:1,stars:0};
for(let k=0;k<3;k++)assert.deepEqual(C.skyState(1+k*40),C.skyState(1+(k+1)*40));
for(let l=1;l<=10;l++){
  const s=C.skyState(l),p=l===1?start:C.skyState(l-1);
  assert(s.sunY>p.sunY&&s.dim<p.dim&&s.stars===0);
}
for(let l=11;l<=20;l++){
  const s=C.skyState(l),p=C.skyState(l-1);
  assert(s.moonY<p.moonY&&s.stars>p.stars);
}
assert.equal(C.skyState(20).stars,C.SKY_STARS);
for(let l=21;l<=30;l++){
  const s=C.skyState(l),p=C.skyState(l-1);
  assert(s.moonY>p.moonY&&s.stars<p.stars);
}
assert.equal(C.skyState(30).stars,0);
for(let l=31;l<=40;l++){
  const s=C.skyState(l),p=C.skyState(l-1);
  assert(s.sunY<p.sunY&&s.dim>p.dim&&s.stars===0);
}
assert.equal(C.skyState(40).dim,1);

/* Down key fires the hook while playing, and still moves the menu cursor. */
const fs=require('fs'),vm=require('vm'),path=require('path');
const noop=()=>{},ctx=new Proxy({},{get:(t,k)=>k==='createImageData'?()=>({data:new Uint8ClampedArray(320*240*4)}):noop});
let keyHandler;
const doc={getElementById:()=>({getContext:()=>ctx,requestFullscreen:noop}),
  createElement:()=>({getContext:()=>ctx}),querySelectorAll:()=>[],
  addEventListener:(k,f)=>{if(k==='keydown')keyHandler=f},fullscreenElement:null};
const uiSrc=fs.readFileSync(path.join(__dirname,'..','preview.js'),'utf8')
  .replace(/^\(\(\) => \{/,'').replace(/\}\)\(\);\s*$/,'');
const sandbox={GoldCore:C,document:doc,performance:{now:()=>0},requestAnimationFrame:noop,
  localStorage:{getItem:()=>null,setItem:noop},
  Audio:function(){return {play:()=>Promise.resolve(),pause:noop,cloneNode(){return this},setAttribute:noop}},
  console,Math,Date,Set,Array,Uint8ClampedArray};
sandbox.globalThis=sandbox;
vm.runInNewContext(uiSrc+'\n;globalThis.__m=()=>m;globalThis.__sel=()=>sel;',sandbox);
const key=k=>keyHandler({key:k,preventDefault:noop,repeat:false});
assert.equal(sandbox.__m().phase,'title');
key('ArrowDown');assert.equal(sandbox.__sel(),1);
key('ArrowUp');assert.equal(sandbox.__sel(),0);
const playing=sandbox.__m();playing.phase='play';playing.hook='aim';
key('ArrowUp');assert.equal(playing.hook,'aim');
key('ArrowDown');assert.equal(playing.hook,'extend');
console.log('Browser rules passed.');
