// Functional execution of the revised AVR binaries with simplified peripherals.
const fs = require('node:fs');
const path = require('node:path');
const { CPU, avrInstruction } = require('avr8js');
const root = __dirname;
const R = {ADCL:0x24,ADCH:0x25,ADCSRA:0x26,UCSRA:0x2b,UDR:0x2c,
  PORTA:0x3b,PORTB:0x38,PORTC:0x35,PORTD:0x32,TCCR0:0x53,OCR0:0x5c,TCNT1L:0x4c,TCNT1H:0x4d};
function load(name) {
  const mem=new Uint8Array(32768); let base=0;
  for (const line of fs.readFileSync(path.join(root, process.argv[2]==='build' ? 'build' : name==='transmitter' ? 'Medo_Transm/Debug' : 'Sob/Sob/Debug', process.argv[2]==='build' ? name+'.hex' : name==='transmitter' ? 'Sobieh_Transm.hex' : 'Sobieh_Reciever.hex'),'utf8').split(/\r?\n/)) {
    if(!line.startsWith(':')) continue;
    const r=Buffer.from(line.slice(1),'hex');
    if([...r].reduce((a,b)=>a+b,0)&255) throw Error('Invalid HEX');
    if(r[3]===0) mem.set(r.subarray(4,4+r[0]),base+r.readUInt16BE(1));
    if(r[3]===2) base=r.readUInt16BE(4)<<4;
    if(r[3]===4) base=r.readUInt16BE(4)<<16;
  }
  return new CPU(new Uint16Array(mem.buffer),2048);
}
function execute(cpu,done,max=200_000_000) {
  let steps=0;
  while(!done() && cpu.cycles<max){avrInstruction(cpu);cpu.tick();steps++;}
  if(!done()) throw Error(`Timeout PC=${cpu.pc.toString(16)} cycles=${cpu.cycles}`);
  return {cycles:cpu.cycles,steps};
}
function testTransmitter() {
  const cpu=load('transmitter'), raw=[0,36,72,100,396,400,1023];
  const sent=[],display=[]; let n=0;
  cpu.data[R.UCSRA]=0x20;
  cpu.writeHooks[R.ADCSRA]=(v)=>{
    let next=v;
    if(v&0x40){const x=raw[Math.min(n++,raw.length-1)];cpu.data[R.ADCL]=x&255;cpu.data[R.ADCH]=x>>8;next=(v&~0x40)|0x10;}
    else if(v&0x10) next=v&~0x10;
    cpu.data[R.ADCSRA]=next;return true;
  };
  cpu.writeHooks[R.UCSRA]=(v)=>{cpu.data[R.UCSRA]=v|0x20;return true;};
  cpu.writeHooks[R.UDR]=(v)=>{sent.push({value:v,cycle:cpu.cycles});return true;};
  cpu.writeHooks[R.PORTB]=(v)=>{if(sent.length)display.push([cpu.data[R.PORTC],v]);return false;};
  const stats=execute(cpu,()=>display.length===raw.length);
  const digits=[0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f];
  const values=raw.map(v=>Math.floor(v/4)>99?255:Math.floor(v/4));
  const expected=values.map(v=>v===255?[0x40,0x40]:[digits[Math.floor(v/10)],digits[v%10]]);
  const intervals=sent.slice(1).map((s,i)=>s.cycle-sent[i].cycle);
  return {pass:JSON.stringify(sent.map(x=>x.value))===JSON.stringify(values)&&JSON.stringify(display)===JSON.stringify(expected),values,display,intervals,...stats};
}
function testReceiver() {
  const cpu=load('receiver');
  const samples=[0,9,10,24,25,29,30,34,35,39,40,99,100,255,{value:42,flags:0x10},{value:42,flags:0x08},18];
  let index=0, due=0, pending=false, current=null, lastRead=-1, latch=0, lastReadCycle=0;
  const observations=[],offTransitions=[],lcd={half:null,rs:0,cursor:0,mem:Array(80).fill(' ')};
  cpu.data[R.UCSRA]=0x20;
  cpu.readHooks[R.TCNT1L]=()=>{const t=(Math.floor(cpu.cycles/1024)&0xffff);latch=t>>8;return t&255;};
  cpu.readHooks[R.TCNT1H]=()=>latch;
  cpu.writeHooks[R.UCSRA]=(v)=>{cpu.data[R.UCSRA]=v|0x20;return true;};
  cpu.readHooks[R.UCSRA]=()=>{
    if(lastRead>=0 && observations.length<=lastRead) {
      observations.push({input:current,portA:cpu.data[R.PORTA]&15,pwm:cpu.data[R.OCR0],pwmConnected:!!(cpu.data[R.TCCR0]&0x20),lcd:lcd.mem.slice(0,16).join('')});
    }
    if(!pending && index<samples.length && cpu.cycles>=due){
      const s=samples[index++];cpu.data[R.UDR]=typeof s==='number'?s:s.value;
      cpu.data[R.UCSRA]|=0x80|(typeof s==='number'?0:s.flags);pending=true;
    }
    return cpu.data[R.UCSRA];
  };
  cpu.readHooks[R.UDR]=()=>{current=cpu.data[R.UDR];cpu.data[R.UCSRA]&=~0x98;pending=false;lastRead=index-1;lastReadCycle=cpu.cycles;due=cpu.cycles+3_200_000;return current;};
  cpu.writeHooks[R.TCCR0]=(v,old)=>{
    if((old&0x20)&&!(v&0x20))offTransitions.push({cyclesSinceRead:cpu.cycles-lastReadCycle});
    return false;
  };
  cpu.writeHooks[R.PORTB]=(v,old)=>{
    if((old&1)&&!(v&1)){
      const nibble=cpu.data[R.PORTD]>>4,rs=(v>>1)&1;
      if(lcd.half===null){lcd.half=nibble;lcd.rs=rs;}
      else {const b=(lcd.half<<4)|nibble;lcd.half=null;
        if(lcd.rs){lcd.mem[lcd.cursor%80]=String.fromCharCode(b);lcd.cursor++;}
        else if(b&0x80)lcd.cursor=b&0x7f;
        else if(b===1||b===2){lcd.cursor=0;if(b===1)lcd.mem.fill(' ');}
      }
    }
    return false;
  };
  const stats=execute(cpu,()=>lastRead===samples.length-1 && cpu.cycles>=due+22_000_000);
  const final={portA:cpu.data[R.PORTA]&15,pwm:cpu.data[R.OCR0],pwmConnected:!!(cpu.data[R.TCCR0]&0x20),pwmPin:!!(cpu.data[R.PORTB]&8),lcd:lcd.mem.slice(0,16).join('')};
  const expected=samples.map(s=>typeof s==='object'||s>99?{portA:0,pwm:0,connected:false}:{portA:s<25?4:1,pwm:s<25?150:s<30?25:s<35?100:s<40?150:250,connected:true});
  const timeoutCycles=offTransitions.at(-1)?.cyclesSinceRead;
  const pass=observations.length===expected.length && observations.every((o,i)=>o.portA===expected[i].portA&&o.pwm===expected[i].pwm&&o.pwmConnected===expected[i].connected
      && (expected[i].connected ? o.lcd.slice(12,14)===String(o.input).padStart(2,' ') : o.lcd.startsWith('Input fault')))
    && final.portA===0&&final.pwm===0&&!final.pwmConnected&&!final.pwmPin&&final.lcd.startsWith('Input fault')
    && observations.at(-1).lcd.includes('18') && timeoutCycles>=15_900_000 && timeoutCycles<=16_100_000;
  return {pass,observations,expected,final,timeoutCycles,...stats};
}
const transmitter=testTransmitter(),receiver=testReceiver();
console.log(JSON.stringify({transmitter,receiver},null,2));
if(!transmitter.pass||!receiver.pass)process.exitCode=1;
