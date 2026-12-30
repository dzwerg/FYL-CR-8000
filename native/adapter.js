// DPF owns audio. WASM is used only for offline export and the factory table.
let applying = false;
function snapshot() {
  const values = [...s.channels.flat(), +s.modern, +running, s.bank + 1, ...s.global];
  for (const bank of s.banks)
    for (const row of bank) values.push(row & 65535, row >>> 16);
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
    const n = [36,38,45,50,64,63,62,56,75,37,49,42,46,39][d.hit[0]];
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
  if (i===225) {
    steps.forEach((b,j)=>b.classList.toggle("now",j===value-1));
    if (value===32 && running) {
      if(back!==null){s.bank=back;back=null;draw()}
      else if(song){s.bank=list()[++bar%list().length];draw()}
    }
    return;
  }
  if(i<0||i>=225||Math.abs(last[i]-value)<.000001)return;
  last[i]=value;
  if(i<56)s.channels[i>>2][i%4]=value;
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
        $("play").textContent=running?"■ Stop":"▶ Start";
        $("play").classList.toggle("on",running);
      } finally {applying=false;pendingDraw=false}
    });
  }
};
