"use strict";
const ensure=(value,msg)=>{if(!value)throw Error(msg);};
async function verify(ops,ready,input){
 ensure(ops&&typeof ops.select==="function"&&typeof ops.read==="function","Readback operations missing");
 ensure(ready&&ready.state===3&&Number.isInteger(ready.lease)&&ready.lease>0&&ready.lease<=0xffffffff&&Number.isInteger(ready.event)&&ready.event>0&&ready.event<=0xffffffff,"Not ready");
 ensure(input instanceof Uint8Array&&input.length>=1&&input.length<=4096&&ready.total===input.length&&ready.written===input.length,"Invalid expected bytes");
 const expected=new Uint8Array(input),received=new Uint8Array(expected.length);
 for(let off=0;off<expected.length;off+=10){
  const selector=new Uint8Array(10),v=new DataView(selector.buffer);
  v.setUint32(0,ready.lease,true);v.setUint32(4,ready.event,true);v.setUint16(8,off,true);
  await ops.select(selector);const frame=await ops.read();
  const count=Math.min(10,expected.length-off);
  ensure(ArrayBuffer.isView(frame)&&frame.byteLength===10+count,"Readback length");
  const d=new DataView(frame.buffer,frame.byteOffset,frame.byteLength);
  ensure(d.getUint32(0,true)===ready.lease&&d.getUint32(4,true)===ready.event&&d.getUint16(8,true)===off,"Readback identity/offset");
  for(let j=0;j<count;j++){const b=d.getUint8(j+10);ensure(b===expected[off+j],"Readback byte mismatch");received[off+j]=b;}
 }
 return received;
}
module.exports={verify};
