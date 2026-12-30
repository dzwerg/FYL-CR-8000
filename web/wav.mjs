export function wav(parts,rate){
 const bytes=parts.reduce((n,a)=>n+a.byteLength,0)
 const h=new DataView(new ArrayBuffer(44))
 const str=(i,s)=>[...s].forEach((c,j)=>h.setUint8(i+j,c.charCodeAt(0)))
 str(0,'RIFF');str(8,'WAVEfmt ');str(36,'data')
 for(const [i,x] of [[4,36+bytes],[16,16],[24,rate],[28,4*rate],[40,bytes]])h.setUint32(i,x,true)
 for(const [i,x] of [[20,1],[22,2],[32,4],[34,16]])h.setUint16(i,x,true)
 return new Blob([h,...parts],{type:'audio/wav'})
}
