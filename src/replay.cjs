'use strict'
// In-memory replay of this particular hybrid ISO. Requires Node.js 22.2+.
// No file or device writes. The exact project base and an aligned Mode 1
// sector source are required. The finished ISO itself can act as that source.
const fs=require('node:fs'), assert=require('node:assert/strict')
const {crc32}=require('node:zlib')
const sha=data=>require('node:crypto').createHash('sha256').update(data).digest('hex')
const record=require('../disc.json')
const {sectors:N,artwork:{startLba:start,endLbaExclusive:end}}=record
const [base,donor]=process.argv.slice(2)
if (!base || !donor) {
  console.log('Usage: node src/replay.cjs v1.4-D5.iso aligned-mode1.iso')
  process.exit(0)
}
assert.equal(fs.statSync(donor).size,record.bytes)
assert.ok(fs.statSync(base).isFile() && fs.statSync(donor).isFile())
const B=2048,S=512
const prev=fs.readFileSync(base)
assert.equal(sha(prev),'16df1e3aeefe7dd1cafabb470f9fbdf7d73a11c29d3d189d90923e49093d3292')
assert.equal(prev.length,start*B)
const u64=(buf,n)=>Number(buf.readBigUInt64LE(n))
const put=(buf,n,val)=>buf.writeBigUInt64LE(BigInt(val),n)
const header=prev.subarray(512,1024)
assert.equal(header.toString('ascii',0,8),'EFI PART')
const oldEnd=u64(header,32),newEnd=N*4-1,len=header.readUInt32LE(12)
assert.equal(oldEnd,1124847);assert.equal(len,92)
const backup=prev.subarray(oldEnd*S,(oldEnd+1)*S)
const oldIndex=u64(backup,72),newIndex=newEnd-62
const table=prev.subarray(1024,32768)
assert.equal(table.length,header.readUInt32LE(80)*header.readUInt32LE(84))
assert.equal(crc32(table),header.readUInt32LE(88))
assert(table.equals(prev.subarray(oldIndex*S,oldEnd*S)))
const checksum=h=>{const tmp=Buffer.from(h.subarray(0,len));tmp.writeUInt32LE(0,16);return crc32(tmp)}
for(const hdr of [header,backup])assert.equal(checksum(hdr),hdr.readUInt32LE(16))
assert.equal(u64(header,48),oldIndex-1)
assert.equal(oldIndex,281196*4+1)
assert(!prev.subarray((oldEnd+1)*S).some(x=>x!==0))
assert.equal(prev.readUInt32LE(458),oldEnd)
const out=Buffer.alloc(N*B)
prev.copy(out,0,0,oldIndex*S)
const first=out.subarray(S,S*2)
const last=out.subarray(newEnd*S)
backup.copy(last)
table.copy(out,newIndex*S)
put(first,32,newEnd);put(last,24,newEnd);put(last,72,newIndex)
for(const g of [first,last]){
 put(g,48,newIndex-1);g.writeUInt32LE(checksum(g),16)
}
// Retain original xorriso protective MBR geometry (64 heads, 32 sectors).
const chs=i=>{const c=Math.floor(i/2048);return Buffer.from([Math.floor(i/32)%64,(i%32+1)|((c>>2)&192),c&255])}
assert(chs(oldEnd).equals(prev.subarray(451,454)))
chs(newEnd).copy(out,451)
out.writeUInt32LE(newEnd,458)
// As in the source, the primary optical descriptor spans the whole GPT.
// The Joliet and offset partition descriptors refer to partition 1 only.
assert.equal(prev.readUInt32LE(16*B+80),(oldEnd+1)/4)
assert.equal(prev.readUInt32BE(16*B+84),(oldEnd+1)/4)
out.writeUInt32LE(N,16*B+80);out.writeUInt32BE(N,16*B+84)
// xorriso on random-access media also keeps an internal session header at LBA 48.
// It expresses its own ISO volume length relative to 48, with absolute GPT LBAs.
const session=48*B
const sub=out.subarray(session+S,session+2*S)
assert.equal(u64(sub,32),oldEnd); assert.equal(sub.readUInt32LE(16),checksum(sub))
assert.equal(sub.readUInt32LE(88),crc32(out.subarray(session+1024,session+32768)))
put(sub,32,newEnd);put(sub,48,newIndex-1);sub.writeUInt32LE(checksum(sub),16)
chs(newEnd).copy(out,session+451)
out.writeUInt32LE(newEnd,session+458)
assert.equal(prev.readUInt32LE(64*B+80),(oldEnd+1)/4-48)
out.writeUInt32LE(N-48,64*B+80);out.writeUInt32BE(N-48,64*B+84)
// The file tree, boot catalog, boot images and appended FAT partition stay put.
// DIS Mode 1 bytes already account for absolute position. No shifts or recoding.
const f=fs.openSync(donor,'r')
let pos=start*B
while(pos<end*B){
 const n=fs.readSync(f,out,pos,Math.min(4*1024*1024,end*B-pos),pos);assert(n>0);pos+=n
}
fs.closeSync(f)
const digest=sha(out)
assert(out.subarray(65*B,281196*B).equals(prev.subarray(65*B,281196*B)))
assert.equal(out.length,735232000)
assert.equal(sha(out.subarray(start*B,end*B)),record.artwork.sha256)
assert.equal(digest,record.sha256)
console.log('Replayed disc layout in memory. SHA-256',digest)
