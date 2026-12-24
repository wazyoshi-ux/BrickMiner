const fs=require('fs'),path=require('path'),assert=require('assert');
for(const name of ['shot','reel','grab','cash','blast','round','lost','buy','denied','music']) {
  const b=fs.readFileSync(path.join(__dirname,'..','assets','sounds',name+'.wav'));
  assert.equal(b.toString('ascii',0,4),'RIFF'); assert.equal(b.toString('ascii',8,12),'WAVE');
  assert.equal(b.readUInt16LE(20),1); assert.equal(b.readUInt16LE(22),1);
  assert.equal(b.readUInt32LE(24),22050); assert.equal(b.readUInt16LE(34),16);
  assert.equal(b.readUInt32LE(40),b.length-44);
}
console.log('Audio assets passed.');
