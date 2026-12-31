// DPF owns audio. WASM is used only for offline export and the factory table.
const allowClock=document.documentElement.dataset.clock==="true";
let applying = false, hostSync=false, clockMode=0;
function displaySync(){
  $("sync").textContent=hostSync?"DAW on":["DAW off","Clock In","Clock Out"][clockMode];
  $("sync").classList.toggle("on",hostSync || clockMode!==0);
}
displaySync();
$("sync").onclick=()=>{
  if(hostSync){
    hostSync=false;
    clockMode=allowClock?1:0;
  }else if(clockMode)clockMode=(clockMode+1)%3;
  else hostSync=true;
  displaySync();
  flush();
};
function armLearn(on) {
  learning=on;
  $("learn").classList.toggle("on",on);
  $("learn").textContent=on?"Note …":"MIDI Learn";
}
$("learn").onclick=()=>armLearn(!learning && selected<14);
function snapshot() {
  const values = [...s.channels.flat(), +s.modern, +running, s.bank + 1, ...s.global];
  for (const bank of s.banks)
    for (const row of bank) values.push(row & 65535, row >>> 16);
  const sequence=list().slice(0,32);
  values.length=226; // skip read-only Step
  values.push(+song,sequence.length);
  for(let i=0;i<32;i++)values.push((sequence[i]??0)+1);
  values[261]=+hostSync;
  values.push(...s.notes);
  values[277]=clockMode;
  return values;
}
let last = snapshot();
function flush() {
  if (applying) return;
  const values = snapshot();
  values.forEach((v, i) => {
    if (Math.abs(v-last[i]) < 0.000001) return;
    last[i] = v;
    window.editParameter(i, true);
    window.setParameterValue(i,v);
    window.editParameter(i,false);
  });
}
function post(d) {
  if (d.hit) {
    armLearn(false);
    const n = s.notes[d.hit[0]];
    window.sendNote(0,n,Math.round(127*d.hit[1]));
    window.sendNote(0,n,0);
  }
  flush();
}
const send = () => {};
const update = flush;
async function audio() {}
let pendingDraw=false;
window.parameterChanged = (i,value) => {
  if(i===277){
    clockMode=last[i]=Math.round(value);
    displaySync();
    return;
  }
  if(i===276){
    if(!learning || selected>=14)return;
    const n=Math.round(value)&127;
    if(n===24 || n===25){
      $("msg").textContent="24/25 · Intro / Fill";
      return;
    }
    remember();
    const old=s.notes.indexOf(n);
    if(old>=0)s.notes[old]=s.notes[selected];
    s.notes[selected]=n;
    armLearn(false);
    $("msg").textContent=names[selected]+" · MIDI "+n;
    flush();
    return;
  }
  if(i>=262 && i<276){
    last[i]=s.notes[i-262]=Math.round(value);
    return;
  }
  if (i===225) {
    steps.forEach((b,j)=>b.classList.toggle("now",j===value-1));
    return;
  }
  if(i===261){
    last[i]=value;
    hostSync=value>=.5;
    displaySync();
    return;
  }
  if(i===260){
    $("msg").textContent="Pattern "+Math.round(value);
    return;
  }
  if(i<0||i>=260||Math.abs(last[i]-value)<.000001)return;
  last[i]=value;
  if(i===226)song=value>=.5;
  else if(i>=227)$("order").value=last.slice(228,228+last[227]).join(" ");
  else if(i<56)s.channels[i>>2][i%4]=value;
  else if(i===56)s.modern=value>=.5;
  else if(i===57)running=value>=.5;
  else if(i===58)s.bank=Math.round(value)-1;
  else if(i<65)s.global[i-59]=value;
  else {
    const j=i-65,b=s.banks[j>>5],r=(j>>1)%16,t=(j%2)*16;
    b[r]=(b[r]&~(65535<<t))|(Math.round(value)<<t);
  }
  if(!pendingDraw){
    pendingDraw=true;
    requestAnimationFrame(()=>{
      applying=true;
      try {
        draw();
        $("song").classList.toggle("on",song);
        $("play").textContent=running?"■ Stop":"▶ Start";
        $("play").classList.toggle("on",running);
      } finally {applying=false;pendingDraw=false}
    });
  }
};
