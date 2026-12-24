const assert=require('assert'),C=require('../preview-core.js');
const fresh=()=>{const m=C.create(42);C.start(m);C.events(m);return m};
for(let seed=1;seed<100;seed++){
  const m=C.create(seed);C.start(m);
  assert.equal(m.objects.length,19);assert.equal(m.target,650);
  assert.equal(m.objects.filter(o=>o.kind===C.K.ROCK).length,6);
  m.objects.forEach((a,i)=>m.objects.slice(0,i).forEach(b=>
    assert((a.x-b.x)**2+(a.y-b.y)**2>(a.radius+b.radius)**2)));
  for(let i=0;i<4;i++)for(let j=0;j<m.objects.length;j++)if(i!==j){
    const a=m.objects[i],b=m.objects[j],dx=a.x-160,dy=a.y-48,cx=b.x-160,cy=b.y-48;
    const len=dx*dx+dy*dy,along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
    if(along>0&&along<len)assert(cross*cross>(b.radius+3)**2*len);
  }
}
function hit(m,k,value){
  m.objects=[{x:160,y:100,kind:k,radius:8,mass:1,value,active:true},
    ...Array.from({length:3},()=>({x:0,y:0,kind:3,radius:0,mass:0,value:400,active:true}))];
  m.angle=0;m.rope=48;m.hook='extend';C.update(m,.01);
}
let m=fresh(),t=m.time;C.pause(m);C.update(m,.5);assert.equal(m.time,t);C.pause(m);
C.fire(m);assert.equal(m.hook,'extend');
m=fresh();hit(m,0,80);assert.equal(m.cargo,0);
for(let i=0;i<100&&m.cargo>=0;i++)C.update(m,.05);
assert.equal(m.cash,80);assert.equal(m.total,80);
m=fresh();hit(m,2,25);m.angle=.7;m.rope=80;
const [tx,ty]=C.tip(m),offset=m.objects[0].radius+3;
C.dynamite(m);assert.equal(m.dynamite,1);assert.equal(m.cash,0);
assert(Math.abs(m.blastX-(tx+Math.sin(.7)*offset))<.01);
assert(Math.abs(m.blastY-(ty+Math.cos(.7)*offset))<.01);
m=fresh();hit(m,5,0);assert(m.blast>0);assert(!m.objects[0].active);
m=fresh();m.target=80;hit(m,0,80);
for(let i=0;i<100&&m.phase==='play';i++)C.update(m,.05);
assert.equal(m.phase,'shop');m.cash=1000;assert(C.buy(m,0));assert(C.buy(m,2));
C.next(m);assert.equal(m.level,2);assert.equal(m.time,67);
m.time=.001;C.update(m,.02);assert.equal(m.phase,'lost');
 m=fresh();let previous=m.objects.length;
for(let level=2;level<=1000;level++){
  m.phase='shop';C.next(m);
  assert.equal(m.level,level);assert(m.objects.length<=previous&&m.objects.length>=9);
  previous=m.objects.length;
  assert(m.objects.slice(0,4).reduce((s,o)=>s+o.value,0)>=m.target);
  for(const o of m.objects.slice(0,4))assert(Math.abs(Math.atan2(o.x-160,o.y-48))<1.43);
}
assert.equal(previous,9);
m=fresh();hit(m,2,25);for(let i=1;i<4;i++)m.objects[i].active=false;
C.dynamite(m);assert(m.objects[0].active&&m.objects[0].kind===3&&m.objects[0].value>=m.target);
assert(m.restock>0);
console.log('Browser rules passed.');
