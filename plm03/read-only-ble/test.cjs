"use strict";
const fs=require("node:fs"), vm=require("node:vm"), assert=require("node:assert/strict");
const src=fs.readFileSync(__dirname+"/index.html","utf8").match(/<script id="probe-core">([\s\S]*?)<\/script>/)[1];
const ctx=vm.createContext({setTimeout,clearTimeout,ArrayBuffer,Uint8Array});
vm.runInContext(src+"\nthis.probe=BlueRetroProbe;",ctx);
const probe=ctx.probe, base=probe.serviceUUID.slice(0,-2);
const data=(a)=>new DataView(Uint8Array.from(a).buffer);
const version=Array.from(Buffer.from("v25.07-beta-24-gddfc31b"));
function fixture(options={}) {
 const calls=[], device={name:options.name||"BlueRetro_MD-GEN_F33E"};
 const chars=probe.table.filter(x=>!(options.omit||[]).includes(x.suffix)).map(x=>{
   const custom=options.props?.[x.suffix];
   const properties=custom||{read:x.expected.includes("R"),write:x.expected.includes("W")};
   return {uuid:base+x.suffix,properties,
    readValue:async()=>{calls.push("read:"+x.suffix);assert(["06","09"].includes(x.suffix));
      if(options.readFailure===x.suffix)throw Error("read failure");
      if(options.readHang===x.suffix)return new Promise(()=>{});
      if(options.drop===x.suffix)device.gatt.connected=false;
      return data(x.suffix==="06"?(options.abi||[2]):(options.version||version));},
    writeValue:()=>{throw Error("writes forbidden");},
    writeValueWithResponse:()=>{throw Error("writes forbidden");},
    writeValueWithoutResponse:()=>{throw Error("writes forbidden");},
    startNotifications:()=>{throw Error("notifications forbidden");}};
 });
 if(options.duplicate)chars.push(chars[0]);
 const service={uuid:options.serviceUUID||probe.serviceUUID,getCharacteristics:async()=>{
   calls.push("list");if(options.listError)throw Error("enumeration failure");return chars;}};
 const server={getPrimaryService:async uuid=>{calls.push("service");assert.equal(uuid,probe.serviceUUID);
   if(options.missingService)throw Error("service missing");return service;}};
 device.gatt={connected:false,connect:async()=>{calls.push("connect");
   if(options.connectError)throw Error("connect failed");
   if(options.delayConnect)await new Promise(r=>setTimeout(r,options.delayConnect));
   device.gatt.connected=true;return server;},
   disconnect:()=>{calls.push("disconnect");device.gatt.connected=false;}};
 const bluetooth={requestDevice:async opts=>{calls.push("chooser");
   assert.equal(opts.filters[0].namePrefix,"BlueRetro");assert.equal(opts.optionalServices[0],probe.serviceUUID);
   if(options.cancel)throw Error("cancelled");return device;}};
 return {bluetooth,device,calls};
}
let passed=0;
async function test(name, opts, check, runOpts={}) {
 const t=fixture(opts);
 const r=await probe.run(t.bluetooth,{isolated:true,timeoutMs:50,...runOpts});
 assert.equal(r.applicationWrites,0);
 check(r,t);
 passed++;console.log("PASS "+name);
}
(async()=>{
 await test("exact stock map and version",{},(r,t)=>{
   assert.equal(r.status,"identity-read");
   assert.equal(r.abi,2);assert.equal(r.firmware.text,"v25.07-beta-24-gddfc31b");
   assert.equal(r.firmware.byteLength,23);assert.equal(r.firmware.possibleTruncation,true);
   assert.equal(r.memoryCardMetadata,true);assert.equal(r.metadata.length,12);
   assert.equal(t.calls.join(","),"chooser,connect,service,list,read:06,read:09,disconnect");
   assert.equal(r.connectedAfterCleanup,false);
 });
 await test("confirmation denied",{},(r,t)=>assert.equal(t.calls.length,0),{isolated:false});
 await test("chooser cancellation",{cancel:true},(r,t)=>assert.equal(t.calls.join(","),"chooser"));
 await test("reject different name",{name:"Other"},(r,t)=>assert.equal(t.calls.includes("connect"),false));
 await test("connection failure",{connectError:true},(r,t)=>assert.equal(t.calls.at(-1),"disconnect"));
 await test("missing service",{missingService:true},(r,t)=>assert.equal(r.service,false));
 await test("reject service identity",{serviceUUID:"wrong"},(r,t)=>assert.equal(t.calls.includes("list"),false));
 await test("no characteristics",{omit:probe.table.map(x=>x.suffix)},(r,t)=>{
   assert.equal(r.status,"metadata-only");assert.equal(r.memoryCardMetadata,false);
   assert.equal(t.calls.some(x=>x.startsWith("read:")),false);
 });
 await test("missing memory data",{omit:["0b"]},r=>assert.equal(r.memoryCardMetadata,false));
 await test("memory data not RW",{props:{"0b":{read:true}}},r=>assert.equal(r.memoryCardMetadata,false));
 await test("ABI unexpectedly writable",{props:{"06":{read:true,write:true}}},(r,t)=>assert.equal(t.calls.includes("read:06"),false));
 await test("firmware unexpectedly signed-writable",{props:{"09":{read:true,authenticatedSignedWrites:true}}},(r,t)=>assert.equal(t.calls.includes("read:09"),false));
 await test("short firmware marked uncertain",{version:[118,49]},r=>assert.equal(r.firmware.possibleTruncation,true));
 await test("bad ABI payload",{abi:[1,2]},(r,t)=>assert.equal(t.calls.includes("read:09"),false));
 await test("bad version bytes",{version:[0x01]},r=>assert.equal(r.firmware,null));
 await test("oversize version",{version:Array(24).fill(65)},r=>assert.equal(r.firmware,null));
 await test("duplicate UUID",{duplicate:true},(r,t)=>assert.equal(t.calls.includes("read:06"),false));
 await test("enumeration error",{listError:true},(r,t)=>assert.equal(t.calls.at(-1),"disconnect"));
 await test("drop after ABI",{drop:"06"},(r,t)=>assert.equal(t.calls.includes("read:09"),false));
 await test("failed read closes",{readFailure:"06"},(r,t)=>assert.equal(t.calls.includes("read:09"),false));
 await test("timed-out read closes",{readHang:"06"},(r,t)=>assert.equal(t.calls.includes("read:09"),false),{timeoutMs:5});
 await test("timeout closes late connection",{delayConnect:20},(r,t)=>{
   assert.equal(r.status,"unavailable");assert.equal(r.reloadBeforeRetry,true);
   setTimeout(()=>{assert.equal(t.device.gatt.connected,false);assert.equal(t.calls.filter(x=>x==="disconnect").length,2);},30);
 },{timeoutMs:5});
 await new Promise(r=>setTimeout(r,40));
 console.log("ALL "+passed+" MOCK SCENARIOS PASS (no radio)");
})().catch(e=>{console.error(e);process.exitCode=1;});
