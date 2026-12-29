"use strict";
const PixselRamClient = (() => {
  const base = "56830f56-5180-fab0-314b-2fa176799b";
  const SERVICE = base + "00", CONTROL = base + "01", DATA = base + "02";
  const LIMIT = 4096, FRAME = 20, CHUNK = FRAME - 10;
  function requireThat(value, message) { if (!value) throw new Error(message); }
  function uuid(x) { return String(x && x.uuid).toLowerCase(); }
  function directWrite(c) {
    const p=c&&c.properties;
    return !!(p&&p.write&&!p.writeWithoutResponse&&!p.authenticatedSignedWrites&&typeof c.writeValueWithResponse==="function");
  }
  function checkChannels(ch) {
    requireThat(ch && uuid(ch.control)===CONTROL && uuid(ch.data)===DATA, "Wrong private characteristic UUID");
    const c=ch.control, d=ch.data;
    requireThat(directWrite(c)&&c.properties.read&&typeof c.readValue==="function" && !c.properties.notify&&!c.properties.indicate, "Unexpected control properties");
    requireThat(directWrite(d)&&!d.properties.read&&!d.properties.notify&&!d.properties.indicate, "Unexpected data properties");
  }
  function validName(name) { return typeof name === "string" && name.startsWith("BlueRetro") && name.length<=128; }
  function approval(opts) {
    requireThat(opts && opts.approved===true && opts.isolated===true && opts.customFirmware===true, "Explicit approval, isolation and custom firmware confirmation required");
    requireThat(validName(opts.expectedName)&&opts.expectedName===opts.actualName, "Selected adapter name does not match");
    requireThat(typeof opts.isConnected==="function"&&opts.isConnected(), "No active GATT connection");
    requireThat(typeof opts.timeoutMs==="number"&&Number.isFinite(opts.timeoutMs)&&opts.timeoutMs>=1&&opts.timeoutMs<=60000,"Invalid timeout");
  }
  function live(opts) { requireThat(opts.isConnected(),"GATT connection lost"); }
  function bounded(task,ms,label,onLate=()=>{}) {
    return new Promise((resolve,reject)=>{
      let timedOut=false;
      const timer=setTimeout(()=>{timedOut=true;reject(new Error(label+" timed out"));},ms);
      Promise.resolve().then(task).then(v=>{
        if(timedOut){try{onLate(v);}catch(_){}return;}
        clearTimeout(timer);resolve(v);
      },e=>{if(!timedOut){clearTimeout(timer);reject(e);}});
    });
  }
  function crc32(bytes) {
    let crc=0xffffffff;
    for(const b of bytes) {
      crc ^= b;
      for(let j=0;j<8;j++) crc=(crc>>>1)^((crc&1)?0xedb88320:0);
    }
    return (~crc)>>>0;
  }
  function decodeStatus(value) {
    requireThat(value&&ArrayBuffer.isView(value)&&value.byteLength===18,"Invalid status length");
    const v=new DataView(value.buffer,value.byteOffset,value.byteLength);
    const s={version:v.getUint8(0),state:v.getUint8(1),lease:v.getUint32(2,true),event:v.getUint32(6,true),
      total:v.getUint16(10,true),written:v.getUint16(12,true),crc:v.getUint32(14,true)};
    requireThat(s.version===1&&s.state<=3,"Unsupported protocol version/state");
    if(s.state===0) requireThat(!s.lease&&!s.event&&!s.total&&!s.written&&!s.crc,"Invalid unarmed status");
    else if(s.state===1) requireThat(s.lease&&!s.event&&!s.total&&!s.written&&!s.crc,"Invalid armed status");
    else requireThat(s.lease&&s.event&&s.total>=1&&s.total<=LIMIT&&s.written<=s.total&&(s.state!==3||s.written===s.total),"Invalid transfer status");
    return Object.freeze(s);
  }
  function begin(lease,event,total,crc) {
    const b=new Uint8Array(15),v=new DataView(b.buffer);
    v.setUint8(0,1);v.setUint32(1,lease,true);v.setUint32(5,event,true);v.setUint16(9,total,true);v.setUint32(11,crc,true);
    return b;
  }
  function dataFrame(lease,event,offset,bytes) {
    requireThat(bytes instanceof Uint8Array&&bytes.length>=1&&bytes.length<=CHUNK,"Invalid data chunk size");
    const b=new Uint8Array(10+bytes.length),v=new DataView(b.buffer);
    v.setUint32(0,lease,true);v.setUint32(4,event,true);v.setUint16(8,offset,true);b.set(bytes,10);
    return b;
  }
  function controlFrame(op,lease,event) {
    const b=new Uint8Array(9),v=new DataView(b.buffer);
    v.setUint8(0,op);v.setUint32(1,lease,true);v.setUint32(5,event,true);
    return b;
  }
  function checkStatus(s,state,lease,event,total,written,crc) {
    requireThat(s.state===state&&s.lease===lease&&s.event===event&&s.total===total&&s.written===written&&s.crc===crc,"Unexpected transfer status; stopped");
  }
  async function readStatus(ch,opts) {
    live(opts);checkChannels(ch);
    const result=await bounded(()=>ch.control.readValue(),opts.timeoutMs,"Read status");
    live(opts);
    return decodeStatus(result);
  }
  async function write(ch,opts,which,frame) {
    live(opts);checkChannels(ch);
    requireThat(frame instanceof Uint8Array&&frame.length>0&&frame.length<=FRAME,"Invalid ATT value length");
    requireThat(which==="control"||which==="data","Invalid write destination");
    await bounded(()=>ch[which].writeValueWithResponse(frame),opts.timeoutMs,"Write with response");
    live(opts);
  }
  async function transfer(ch,input,opts) {
    approval(opts);checkChannels(ch);
    requireThat(input instanceof Uint8Array&&input.length>=1&&input.length<=LIMIT,"File must be 1–4096 bytes");
    requireThat(Number.isInteger(opts.event)&&opts.event>0&&opts.event<=0xffffffff,"Invalid event ID");
    const payload=new Uint8Array(input); // freeze the input against caller edits while awaiting I/O
    const event=opts.event, total=payload.length, crc=crc32(payload);
    const s=await readStatus(ch,opts);
    requireThat(s.state===1,"Adapter is not locally armed and empty; no writes sent");
    const lease=s.lease;
    await write(ch,opts,"control",begin(lease,event,total,crc));
    checkStatus(await readStatus(ch,opts),2,lease,event,total,0,crc);
    let offset=0;
    while(offset<total) {
      const part=payload.subarray(offset,Math.min(offset+CHUNK,total));
      await write(ch,opts,"data",dataFrame(lease,event,offset,part));
      offset+=part.length;
      checkStatus(await readStatus(ch,opts),2,lease,event,total,offset,crc);
      if(typeof opts.onProgress==="function") opts.onProgress(offset,total);
    }
    await write(ch,opts,"control",controlFrame(2,lease,event));
    const ready=await readStatus(ch,opts);
    checkStatus(ready,3,lease,event,total,total,crc);
    return ready; // not a remote console receipt
  }
  async function discover(bluetooth,opts) {
    requireThat(opts&&opts.isolated===true&&opts.customFirmware===true&&validName(opts.expectedName),"Isolation, exact name and custom firmware required");
    requireThat(Number.isFinite(opts.timeoutMs)&&opts.timeoutMs>=1&&opts.timeoutMs<=60000,"Invalid timeout");
    requireThat(bluetooth&&typeof bluetooth.requestDevice==="function","Web Bluetooth unavailable");
    let device;
    try {
      // Keep stock BlueRetro's namePrefix pattern; allow only private service access.
      device=await bluetooth.requestDevice({filters:[{namePrefix:"BlueRetro"}],optionalServices:[SERVICE]});
      requireThat(device&&device.name===opts.expectedName&&device.gatt,"Wrong adapter selected");
      const server=await bounded(()=>device.gatt.connect(),opts.timeoutMs,"Connect",()=>{if(device.gatt.connected)device.gatt.disconnect();});
      requireThat(device.gatt.connected&&server,"Not connected");
      const service=await bounded(()=>server.getPrimaryService(SERVICE),opts.timeoutMs,"Find private service");
      requireThat(uuid(service)===SERVICE,"Wrong service");
      const characteristics=await bounded(()=>service.getCharacteristics(),opts.timeoutMs,"Find private characteristics");
      requireThat(Array.isArray(characteristics)&&characteristics.length===2,"Unexpected private characteristic count");
      const ch={control:characteristics.find(c=>uuid(c)===CONTROL),data:characteristics.find(c=>uuid(c)===DATA)};
      checkChannels(ch);
      requireThat(device.gatt.connected,"Connection lost");
      return {device,ch};
    }catch(e){
      if(device&&device.gatt){try{device.gatt.disconnect();}catch(_){}}
      throw e;
    }
  }
  return Object.freeze({SERVICE,CONTROL,DATA,LIMIT,FRAME,CHUNK,crc32,decodeStatus,transfer,discover});
})();
if(typeof module!=="undefined"&&module.exports)module.exports=PixselRamClient;
