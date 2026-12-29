"use strict";
const assert=require("node:assert/strict");
const {spawn}=require("node:child_process");
const {createInterface}=require("node:readline");
const {once}=require("node:events");
const path=require("node:path");
const fs=require("node:fs");
const {verify}=require("./verify.cjs");
const ROOT="56830f56-5180-fab0-314b-2fa176799b",NAME="BlueRetro_MD-GEN_TEST";
const hex=b=>Buffer.from(b).toString("hex");
class Pipe{
 constructor(exe){this.proc=spawn(exe,[],{stdio:["pipe","pipe","inherit"]});this.lines=createInterface({input:this.proc.stdout})[Symbol.asyncIterator]();}
 async request(s){this.proc.stdin.write(s+"\n");const a=await this.lines.next();assert(!a.done,"C parser stopped");return a.value;}
 async close(){const done=once(this.proc,"exit");this.proc.stdin.end();const [code]=await done;assert.equal(code,0);}
}
function chars(pipe,{mutate,disconnectAt}={}){
 let writes=0,reads=0,connected=true;const trace=[];
 const wr=kind=>async bytes=>{
  assert(connected);assert(ArrayBuffer.isView(bytes));assert(bytes.byteLength<=20);
  writes++;if(disconnectAt===writes){connected=false;throw Error("injected disconnect");}
  let buf=Uint8Array.from(new Uint8Array(bytes.buffer,bytes.byteOffset,bytes.byteLength));
  if(mutate)buf=mutate(kind,buf,writes);
  trace.push({kind,bytes:buf});
  const a=await pipe.request(kind+" "+hex(buf));if(a!=="OK")throw Error("ATT rejected "+a);
 };
 return {control:{uuid:ROOT+"01",properties:{read:true,write:true},async readValue(){
  assert(connected);reads++;const s=await pipe.request("R");const b=Uint8Array.from(Buffer.from(s,"hex"));assert.equal(b.length,18);return new DataView(b.buffer,b.byteOffset,b.byteLength);
 },writeValueWithResponse:wr("C")},
 data:{uuid:ROOT+"02",properties:{write:true},writeValueWithResponse:wr("D")},
 isConnected:()=>connected,trace,counts:()=>({writes,reads})};
}
function payload(n){return Uint8Array.from({length:n},(_,i)=>(Math.imul(i+1,157)^(i>>>3)^n)&255);}
async function main(){
 const {transfer}=require(path.resolve(process.argv[2]));assert.equal(typeof transfer,"function");
 const p=new Pipe(path.resolve(process.argv[3]));let cases=0,bytes=0,writes=0;const ready=[];
 const opts=(x,event)=>({approved:true,isolated:true,customFirmware:true,expectedName:NAME,actualName:NAME,event,isConnected:x.isConnected,timeoutMs:10000});
 try{
  for(const n of [1,9,10,11,19,20,21,255,256,3584,4096]){
   const lease=cases+11,event=100+n;assert.equal(await p.request("A "+lease),"OK");
   const x=chars(p),body=payload(n);const status=await transfer({control:x.control,data:x.data},body,opts(x,event));assert(status);
   assert.equal(await p.request("V"),"ERR");
   const ops={select:async b=>assert.equal(await p.request("S "+hex(b)),"OK"),
      read:async()=>Uint8Array.from(Buffer.from(await p.request("V"),"hex"))};
   const received=hex(await verify(ops,status,body));assert.equal(received,hex(body));
   assert.equal(await p.request("U"),"ERR");
   const last=await p.request("V");assert.equal(await p.request("V"),last);
   const wrong={...ops,read:async()=>{const b=await ops.read();b[10]^=1;return b;}};
   await assert.rejects(()=>verify(wrong,status,body),/byte mismatch/);
   ready.push({length:n,expected:hex(body),received});
   assert.equal(x.trace.filter(i=>i.kind==="D").length,Math.ceil(n/10));
   assert.equal(x.trace.filter(i=>i.kind==="C").length,2);
   bytes+=n;writes+=x.counts().writes;cases++;
  }
  assert.equal(await p.request("Z"),"OK");const x=chars(p);
  await assert.rejects(()=>transfer({control:x.control,data:x.data},payload(11),opts(x,200)));
  assert.equal(x.counts().writes,0);cases++;
  assert.equal(await p.request("A 80"),"OK");const y=chars(p,{mutate:(kind,b)=>{if(kind==="D")b[10]^=1;return b;}});
  await assert.rejects(()=>transfer({control:y.control,data:y.data},payload(11),opts(y,201)));
  assert.equal(await p.request("V"),"ERR");cases++;
  assert.equal(await p.request("A 81"),"OK");const z=chars(p,{disconnectAt:3});
  await assert.rejects(()=>transfer({control:z.control,data:z.data},payload(21),opts(z,202)));
  assert.equal(z.counts().writes,3);assert.equal(await p.request("V"),"ERR");cases++;
  assert.equal(await p.request("A 82"),"OK");const w=chars(p);w.data.uuid="56830f56-5180-fab0-314b-2fa176799a0b";
  await assert.rejects(()=>transfer({control:w.control,data:w.data},payload(11),opts(w,203)));
  assert.equal(w.counts().writes,0);cases++;
  if(process.argv[4])fs.writeFileSync(process.argv[4],JSON.stringify(ready)+"\n");
  console.log("PASS",cases,"transfer/readback scenarios;",bytes,"independently read-back bytes;",writes,"successful transfer writes");
 }finally{await p.close();}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
