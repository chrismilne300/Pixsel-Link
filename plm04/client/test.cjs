"use strict";
const assert=require("node:assert/strict");
const C=require("./client.js");
const approved={approved:true,isolated:true,customFirmware:true,expectedName:"BlueRetro_MD-GEN_TEST",actualName:"BlueRetro_MD-GEN_TEST",event:0x12345678,timeoutMs:5000,isConnected:()=>true};
let passed=0;
function status(v){
 const b=new Uint8Array(18),d=new DataView(b.buffer);
 d.setUint8(0,v.version??1);d.setUint8(1,v.state);d.setUint32(2,v.lease,true);d.setUint32(6,v.event,true);
 d.setUint16(10,v.total,true);d.setUint16(12,v.written,true);d.setUint32(14,v.crc,true);return d;
}
function mock(opts={}){
 const s={state:1,lease:0x87654321,event:0,total:0,written:0,crc:0,...opts.status};
 const writes=[],reads=[],data=[];
 const ch={
   control:{uuid:C.CONTROL,properties:{read:true,write:true},readValue:async()=>{
     reads.push("control");
     if(opts.readFailAt===reads.length)throw Error("read failed");
     if(opts.statusAt===reads.length)return opts.badStatus;
     return status(s);
   },writeValueWithResponse:async(b)=>apply("control",b)},
   data:{uuid:C.DATA,properties:{write:true},writeValueWithResponse:async(b)=>apply("data",b)}
 };
 function apply(which,b){
   assert.ok(b.length<=20);
   const x=new Uint8Array(b),v=new DataView(x.buffer);
   writes.push({which,bytes:x});
   if(opts.writeFailAt===writes.length)throw Error("write failed");
   if(opts.stallWriteAt===writes.length)return new Promise(()=>{});
   if(which==="control"){
     assert.equal(v.getUint32(1,true),s.lease);
     if(x[0]===1){assert.equal(x.length,15);assert.equal(s.state,1);s.state=2;s.event=v.getUint32(5,true);s.total=v.getUint16(9,true);s.crc=v.getUint32(11,true);}
     else{assert.equal(x[0],2);assert.equal(x.length,9);assert.equal(v.getUint32(5,true),s.event);assert.equal(data.length,s.total);assert.equal(C.crc32(data),s.crc);s.state=3;}
   }else{
      assert.equal(s.state,2);assert.equal(v.getUint32(0,true),s.lease);assert.equal(v.getUint32(4,true),s.event);assert.equal(v.getUint16(8,true),s.written);
      assert.ok(x.length>=11&&x.length<=20);data.push(...x.subarray(10));s.written=data.length;
   }
 }
 return {ch,s,writes,reads,data};
}
async function test(name,fn){await fn();passed++;console.log("PASS "+name);}
async function fail(name,fn){await test(name,fn);}
async function run(){
 await test("IEEE CRC32",()=>assert.equal(C.crc32(Buffer.from("123456789")),0xcbf43926));
 for(const n of [1,10,11,19,20,21,244,500,3584,4096]){
   await test("min-MTU full file "+n,async()=>{
     const m=mock(),payload=Uint8Array.from({length:n},(_,i)=>(i*31+n)&255);
     const r=await C.transfer(m.ch,payload,approved);
     assert.equal(r.state,3);assert.equal(r.total,n);assert.deepEqual(m.data,[...payload]);assert.equal(m.writes.length,2+Math.ceil(n/10));
     assert.equal(m.reads.length,3+Math.ceil(n/10));assert.equal(m.writes[0].which,"control");assert.equal(m.writes.at(-1).which,"control");
   });
 }
 for(const key of ["approved","isolated","customFirmware"]){
   await fail("missing "+key,async()=>{const m=mock();await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),{...approved,[key]:false}));assert.equal(m.writes.length,0);assert.equal(m.reads.length,0);});
 }
 for(const [name,patch] of [["name mismatch",{actualName:"BlueRetro_OTHER"}],["invalid event",{event:0}],["lost connection",{isConnected:()=>false}],["invalid timeout",{timeoutMs:0}]]){
   await fail(name,async()=>{const m=mock();await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),{...approved,...patch}));assert.equal(m.writes.length,0);});
 }
 for(const [name,payload] of [["empty",new Uint8Array(0)],["too long",new Uint8Array(4097)],["wrong type",[1]]]){
   await fail(name,async()=>{const m=mock();await assert.rejects(C.transfer(m.ch,payload,approved));assert.equal(m.writes.length,0);});
 }
 await fail("stock control UUID refused",async()=>{const m=mock();m.ch.control.uuid="56830f56-5180-fab0-314b-2fa176799a07";await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("stock data UUID refused",async()=>{const m=mock();m.ch.data.uuid="56830f56-5180-fab0-314b-2fa176799a0b";await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("write-without-response refused",async()=>{const m=mock();m.ch.data.properties.writeWithoutResponse=true;await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("unarmed adapter",async()=>{const m=mock({status:{state:0,lease:0}});await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("busy adapter",async()=>{const m=mock({status:{state:2,event:5,total:10,written:2,crc:4}});await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("malformed status length",async()=>{const m=mock({statusAt:1,badStatus:new DataView(new ArrayBuffer(17))});await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("unsupported status version",async()=>{const m=mock({status:{version:2}});await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,0);});
 await fail("status lease mismatch",async()=>{const m=mock({statusAt:2,badStatus:status({state:2,lease:7,event:approved.event,total:1,written:0,crc:0})});await assert.rejects(C.transfer(m.ch,new Uint8Array([1]),approved));assert.equal(m.writes.length,1);});
 await fail("partial/status mismatch stops before commit",async()=>{const m=mock({statusAt:3,badStatus:status({state:2,lease:0x87654321,event:approved.event,total:12,written:0,crc:0})});await assert.rejects(C.transfer(m.ch,new Uint8Array(12),approved));assert.equal(m.writes.length,2);});
 await fail("write rejection stops",async()=>{const m=mock({writeFailAt:2});await assert.rejects(C.transfer(m.ch,new Uint8Array(12),approved));assert.equal(m.writes.length,2);});
 await fail("read rejection stops",async()=>{const m=mock({readFailAt:2});await assert.rejects(C.transfer(m.ch,new Uint8Array(12),approved));assert.equal(m.writes.length,1);});
 await fail("write timeout stops",async()=>{const m=mock({stallWriteAt:2});await assert.rejects(C.transfer(m.ch,new Uint8Array(12),{...approved,timeoutMs:10}));assert.equal(m.writes.length,2);});
 await fail("no commit on lost connection",async()=>{const m=mock();await assert.rejects(C.transfer(m.ch,new Uint8Array(12),{...approved,isConnected:()=>m.writes.length<2}));assert.equal(m.writes.length,2);});
 const discoverOpts={customFirmware:true,isolated:true,expectedName:approved.expectedName,timeoutMs:5000};
 function btMock({name=approved.expectedName,serviceUUID=C.SERVICE,missing=false,stock=false}={}){
   const m=mock();let disconnects=0,connects=0;
   const device={name,gatt:{connected:false,async connect(){this.connected=true;connects++;return this;},disconnect(){this.connected=false;disconnects++;},
    async getPrimaryService(s){assert.equal(s,C.SERVICE);return {uuid:serviceUUID,async getCharacteristics(){return stock?[{...m.ch.control,uuid:"56830f56-5180-fab0-314b-2fa176799a07"},m.ch.data]:missing?[m.ch.control]:[m.ch.control,m.ch.data];}};}}};
   return {bt:{async requestDevice(o){assert.deepEqual(o,{filters:[{namePrefix:"BlueRetro"}],optionalServices:[C.SERVICE]});return device;}},device,m,counts:()=>({connects,disconnects})};
 }
 await test("discover exact private endpoint only",async()=>{const b=btMock();const r=await C.discover(b.bt,discoverOpts);assert.equal(r.device,b.device);assert.equal(b.m.writes.length,0);assert.equal(b.m.reads.length,0);});
 for(const [name,params] of [["wrong adapter name",{name:"BlueRetro_WRONG"}],["stock characteristic",{stock:true}],["missing private data",{missing:true}],["wrong service",{serviceUUID:"56830f56-5180-fab0-314b-2fa176799a00"}]]){
   await fail("discover "+name,async()=>{const b=btMock(params);await assert.rejects(C.discover(b.bt,discoverOpts));assert.equal(b.counts().disconnects,1);assert.equal(b.m.writes.length,0);});
 }
 console.log("PASS "+passed+" client scenarios");
}
run().catch(e=>{console.error(e);process.exitCode=1;});
