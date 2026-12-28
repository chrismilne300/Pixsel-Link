"""Reverse delivery reference, no wire type/GPIO/real storage.
Local caller owns approval; CRC is integrity, not authentication."""
from dataclasses import dataclass
import zlib
MAX=500
CHUNK=10
@dataclass(frozen=True)
class Offer:
    game:int
    event:int
    length:int
    crc:int
    @property
    def count(self):return (self.length+CHUNK-1)//CHUNK
    def valid(self):return 0<self.game<=65535 and 0<self.event<=0xffffffff and 0<self.length<=MAX and 0<=self.crc<=0xffffffff
class Mailbox:
    def __init__(self):
        self.peer=None;self.lease=None;self.current=None;self.last=None
    def grant(self,peer,session):
        if not peer or not 0<session<=0xffffffff or self.peer not in (None,peer):return None
        self.peer=peer;self.lease=object();return self.lease
    def revoke(self):self.lease=None
    def active(self,lease):return lease is not None and lease is self.lease
    def submit(self,lease,game,event,data):
        if not self.active(lease) or not isinstance(data,bytes) or not 0<len(data)<=MAX:return False
        try:data.decode('utf-8','strict')
        except UnicodeDecodeError:return False
        o=Offer(game,event,len(data),zlib.crc32(data))
        if not o.valid():return False
        item=(o,data)
        if self.current:return self.current==item
        if self.last and (self.last[0].game,self.last[0].event)==(game,event):return self.last==item
        self.current=item;return True
    def peek(self,lease):return self.current[0] if self.active(lease) and self.current else None
    def read(self,lease,o,i):
        if not self.active(lease) or not self.current or self.current[0]!=o or not 0<=i<o.count:return None
        return self.current[1][i*CHUNK:(i+1)*CHUNK]
    def receipt(self,lease,o):
        if not self.active(lease) or not isinstance(o,Offer):return False
        if self.current and self.current[0]==o:self.last=self.current;self.current=None;return True
        return bool(self.last and self.last[0]==o)
class Receiver:
    def __init__(self,journal,capacity=16):
        self.journal=journal;self.capacity=capacity;self.reset()
    def reset(self):self.offer=None;self.parts={}
    def start(self,o):
        if not isinstance(o,Offer) or not o.valid():return False
        if o!=self.offer:self.reset();self.offer=o
        return True
    def receive(self,o,i,data):
        if o!=self.offer or o is None or not 0<=i<o.count or not isinstance(data,bytes):return False
        size=CHUNK if i<o.count-1 else o.length-CHUNK*(o.count-1)
        if len(data)!=size:return False
        if i in self.parts and self.parts[i]!=data:self.reset();return False
        self.parts[i]=data;return True
    def commit(self,o):
        if o!=self.offer or o is None or len(self.parts)!=o.count:return False
        data=b''.join(self.parts[i] for i in range(o.count))
        if zlib.crc32(data)!=o.crc:return False
        try:data.decode('utf-8','strict')
        except UnicodeDecodeError:return False
        key=(o.game,o.event)
        if key in self.journal:return self.journal[key]==data
        if len(self.journal)>=self.capacity:return False
        self.journal[key]=data;return True
