onmessage=async({data:{file,s}})=>{
 try{
 const m=await DriftModule({printErr:()=>{}});
 const type=/\.mp3$/i.test(file.name)?1:/\.flac$/i.test(file.name)?2:0;
 const name=['mix.wav','mix.mp3','mix.flac'][type];
 m.FS.writeFile(name,new Uint8Array(await file.arrayBuffer()),{canOwn:true});
 if(m._render(type,...s))throw Error(m.problem||'Unable to decode audio.');
 const n=m.dry[0].length,peaks=Array.from({length:3},()=>new Float32Array(2048));
 const ga=Math.min(1,10**((m.info[1]-m.info[0])/20)),gb=Math.min(1,10**((m.info[0]-m.info[1])/20));
 for(let i=0;i<n;i++){
 let k=Math.floor(i*2048/n)
 for(let c=0;c<2;c++){
 const x=m.dry[c][i],y=m.wet[c][i];
 peaks[0][k]=Math.max(peaks[0][k],Math.abs(x));peaks[1][k]=Math.max(peaks[1][k],Math.abs(y));peaks[2][k]=Math.max(peaks[2][k],Math.abs(x*ga-y*gb))
 }}
 const previews=[...m.dry,...m.wet].map(c=>new Blob([c]));
 const wav=new Blob([m.FS.readFile("out.wav")],{type:'audio/wav'});
 postMessage({n,peaks,previews,wav,info:m.info})
 }catch(e){postMessage({error:e.message||'Render failed. Try a shorter track.'})}
}
