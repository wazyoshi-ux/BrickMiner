// Original 22.05 kHz mono PCM effects and an eight-bar mining tune.
const fs=require('fs'),path=require('path');
const dir=path.join(__dirname,'..','assets','sounds');
fs.mkdirSync(dir,{recursive:true});
const rate=22050, hz=n=>440*2**((n-69)/12);
function wav(name,samples) {
  const b=Buffer.alloc(44+samples.length*2);
  b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);
  b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);
  b.writeUInt32LE(rate,24);b.writeUInt32LE(rate*2,28);b.writeUInt16LE(2,32);
  b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(samples.length*2,40);
  for(let i=0;i<samples.length;i++) b.writeInt16LE(Math.round(Math.max(-1,Math.min(1,samples[i]))*30000),44+2*i);
  fs.writeFileSync(path.join(dir,name+'.wav'),b);
}
function note(out,start,dur,n,amp,wave='tri',end=n) {
  let at=Math.floor(start*rate),count=Math.floor(dur*rate),phase=0;
  for(let i=0;i<count&&at+i<out.length;i++) {
    const t=i/rate, f=hz(n+(end-n)*t/dur);
    phase=(phase+f/rate)%1;
    const v=wave==='square'?(phase<0.25?0.8:-0.3):
      wave==='bell'?Math.sin(phase*2*Math.PI)+0.25*Math.sin(phase*6*Math.PI):1-4*Math.abs(phase-0.5);
    const env=Math.min(1,t/0.005,(dur-t)/0.025)*Math.exp(-t*3.5);
    out[at+i]+=v*env*amp;
  }
}
function effect(name,notes) {
  const out=new Float64Array(Math.ceil((notes.reduce((s,a)=>s+a[1],0)+0.05)*rate));
  let t=0;for(const [n,d,w,e=n] of notes){note(out,t,d,n,0.48,w,e);t+=d}wav(name,out);
}
function deriveReel() {
  /* Slow and soften the existing shot texture into a low rope creak. */
  const source=fs.readFileSync(path.join(dir,'shot.wav'));
  const samples=source.readUInt32LE(40)/2;
  const ratio=.48,count=Math.floor(samples/ratio),out=new Float64Array(count);
  let smooth=0;
  for(let i=0;i<count;i++) {
    const at=i*ratio,lo=Math.floor(at),mix=at-lo;
    const a=source.readInt16LE(44+lo*2)/32768;
    const b=source.readInt16LE(44+Math.min(samples-1,lo+1)*2)/32768;
    smooth+=(a+(b-a)*mix-smooth)*.42;
    const edge=Math.min(1,i/(rate*.012),(count-1-i)/(rate*.022));
    out[i]=smooth*.62*Math.max(0,edge);
  }
  wav('reel',out);
}
if(process.argv[2]==='--reel-only') deriveReel();
else {
effect('shot',[[60,.15,'tri',84]]);
deriveReel();
effect('grab',[[55,.08,'square',48],[67,.09,'tri']]);
effect('cash',[[76,.08,'bell'],[81,.08,'bell'],[88,.22,'bell']]);
effect('blast',[[43,.15,'square',31],[36,.25,'tri',24]]);
effect('round',[[62,.1,'bell'],[66,.1,'bell'],[69,.1,'bell'],[74,.3,'bell']]);
effect('lost',[[57,.15,'tri'],[53,.15,'tri'],[50,.3,'tri']]);
effect('buy',[[72,.07,'bell'],[79,.15,'bell']]);
effect('denied',[[48,.12,'square'],[46,.12,'square']]);
const beat=60/112, out=new Float64Array(Math.round(32*beat*rate));
const chords=[[50,57,62,65],[46,53,58,62],[48,55,60,64],[45,52,57,61],
 [50,57,62,65],[43,50,55,58],[46,53,58,62],[45,52,57,61]];
const tune=[[74,0,77,76],[74,69,72,74],[72,0,76,74],[73,69,0,67],
 [74,77,81,77],[70,0,74,72],[70,69,65,69],[73,76,73,69]];
for(let bar=0;bar<8;bar++) {
 const t=bar*4*beat,c=chords[bar];
 for(let k=0;k<4;k++) {
  note(out,t+k*beat,beat*.8,c[k%2?1:0]-12,.14,'tri');
  note(out,t+(k+.5)*beat,beat*.35,c[2+k%2],.065,'square');
  if(tune[bar][k])note(out,t+k*beat,beat*.8,tune[bar][k],.13,'bell');
 }
}
wav('music',out);
}
console.log(process.argv[2]==='--reel-only'?'Derived a softer, lower reel from the existing shot effect.':'Generated original mining audio.');
