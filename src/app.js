const $=id=>document.getElementById(id)
const workerURL=URL.createObjectURL(new Blob([$('worker').textContent],{type:'text/javascript'}))
const tracks=[],defaults=[1,1,0,0,1,1,-12],controls=[]
let current=null,task=null,mode=1,ac,loaded=null,playing=[],pos=0,origin=0,frame,template=defaults.slice(),generation=0,packing=false
const modes=['dry','wet','delta'],colors=['#91adff','#65f9ef','#ff77bf']
function art(){
 const canvas=$('art'),c=canvas.getContext('2d'),w=canvas.clientWidth,h=canvas.clientHeight
 if(!w)return
 canvas.width=w*2;canvas.height=h*2;c.scale(2,2)
 const mid=w/2,y=h*.65,r=Math.min(w*.32,h*.27,265),cy=y-r*.98
 const sky=c.createLinearGradient(0,0,0,h)
 ;['#080719','#120c32','#321459','#86256c','#140c32','#080719'].forEach((col,i)=>sky.addColorStop([0,.2,.44,.65,.66,1][i],col))
 c.fillStyle=sky;c.fillRect(0,0,w,h)
 let seed=21;const rand=()=>((seed=seed*16807%2147483647)/2147483647)
 for(let j=0;j<w*.29;j++){
 let x=w*rand(),v=y*rand(),a=rand()
 c.fillStyle='rgba(215,225,255,'+(.15+a*.65)+')';c.fillRect(x,v,a*1.7,a*1.7)
 if(a>.972){c.fillRect(x-3,v+.5,8,.7);c.fillRect(x+.6,v-3,.7,8)}
 }
 let halo=c.createRadialGradient(mid,cy,1,mid,cy,r*1.8)
 halo.addColorStop(0,'#ff8368ad');halo.addColorStop(1,'#ff227500');c.fillStyle=halo;c.fillRect(0,0,w,y)
 c.save();c.beginPath();c.arc(mid,cy,r,0,7);c.clip()
 const sun=c.createLinearGradient(0,cy-r,0,y);sun.addColorStop(0,'#ffcd79');sun.addColorStop(.48,'#ff497d');sun.addColorStop(1,'#d321ac')
 c.fillStyle=sun
 for(let j=0;j<34;j++)c.fillRect(0,cy-r+j*r/17,w,r/17*(1-.73*(j/34)**2)+.3)
 c.restore()
 const mesh=c.createLinearGradient(0,y,0,h);mesh.addColorStop(0,'#f958bb');mesh.addColorStop(.35,'#8244d9');mesh.addColorStop(1,'#35256800')
 c.strokeStyle=mesh;c.lineWidth=.85;c.beginPath()
 for(let j=-38;j<=38;j++){c.moveTo(mid+j*w*.009,y);c.lineTo(mid+j*w*.12,h)}
 for(let i=0;i<18;i++){let b=y+(h-y)*(i/18)**2;c.moveTo(0,b);c.lineTo(w,b)}
 c.stroke()
 for(let sign of [-1,1]){
 for(let layer=0;layer<3;layer++){
 const rows=12,cols=43,points=[]
 for(let j=0;j<=rows;j++){
 let row=[]
 for(let i=0;i<=cols;i++){
 let u=i/cols,v=j/rows,x=mid+sign*w*(.045+layer*.044+u*.53+v*.035)
 let ridge=.16+.18*Math.exp(-((u-.65)**2)/.022)+.06*Math.sin(u*19+layer*2+sign)+.024*Math.sin(52*u+sign)
 row.push([x,y+h*(layer*.047+v*.059)-h*(ridge-layer*.04)*Math.min(1,u*2.7)*(1-v)**1.5])
 }
 points.push(row)
 }
 c.beginPath();points[0].forEach(([x,z])=>c.lineTo(x,z));c.lineTo(mid+sign*w,h);c.lineTo(points[0][0][0],points[rows][0][1]);c.closePath()
 c.fillStyle=['#31124b','#1c103c','#100c29'][layer];c.fill()
 c.lineWidth=.75;c.strokeStyle=['#f666b69c','#ac59fcac','#608bff8c'][layer]
 c.beginPath()
 for(let j=0;j<=rows;j++)for(let i=0;i<=cols;i++){
 const pt=points[j][i];if(i){c.moveTo(...points[j][i-1]);c.lineTo(...pt)}
 if(j){c.moveTo(...points[j-1][i]);c.lineTo(...pt)}
 }
 c.stroke()
 }}
}
window.addEventListener('resize',art);art()
$('help').onclick=()=>{
 $('copy').innerHTML='<h2>How it works</h2><p>Drop one or more files. Track Master 4000 analyzes each mix and adjusts tone, dynamics and stereo balance. Keep this tab open while it works.</p><p>Click the waveform to seek. Compare Original and Mastered with Match level on. Difference plays only the changes at matched loudness. It can sound quiet or unusual.</p><p>Start with Medium. Try Light for ambient music or Punchy for drums. Adjusting a control pauses playback and renders again. Apply to all copies settings while keeping each analysis independent.</p><p>Export downloads a 24-bit stereo WAV at 48 kHz. Loudness targets are approximate. Use smaller batches on low-memory devices.</p>'
 $('guide').showModal()
}
$('about').onclick=()=>{
 $('copy').innerHTML='<h2>Privacy & credits</h2><p>Track Master 4000 processes audio in this tab. The app sends no tracks, filenames or analytics to a server. A web host can still log ordinary page requests. The offline cache stores app files only.</p><p>The engine uses 64-bit processing, adaptive spectral EQ, four-band compression, saturation and 4× peak estimation. Loudness and peaks are estimates.</p><p>Built with Emscripten, LLVM and dr_libs.</p><button id=licenses>Download licenses</button>'
 $('licenses').onclick=()=>download(new Blob([decodeURIComponent(escape(atob('LICENSE_TEXT')))]),'Track-Master-4000-licenses.txt');$('guide').showModal()
}
const labels=['Intensity|Light|Medium|Heavy','Tone|Warm|Balanced|Bright','Loudness|Streaming · −14|Loud · −10|Very loud · −8|Custom','Stereo width|Natural|Wide|Extra wide','Bass|Reduced|Neutral|Enhanced','Dynamics|Dynamic|Balanced|Punchy']
for(let row of labels){
 let [name,...opts]=row.split('|'),label=document.createElement('label'),el=document.createElement('select')
 label.textContent=name;label.append(el);$('controls').append(label);controls.push(el)
 opts.forEach(o=>el.add(new Option(o)));el.onchange=change
}
function sync(){
 const s=current?.s||template
 controls.forEach((v,i)=>v.selectedIndex=s[i]);$('custom').value=s[6];$('extra').hidden=s[2]!==3;$('custom').oninput()
}
$('custom').oninput=()=>$('target').textContent=$('custom').value+' LUFS'
$('custom').onchange=change
function change(){set([...controls.map(v=>v.selectedIndex),+$('custom').value])}
function set(s){if(!current)return;current.s=s;invalidate(current);sync();refresh();run()}
$('reset').onclick=()=>set(defaults.slice())
$('apply').onclick=()=>{
 template=current.s.slice()
 for(let t of tracks)if(t!==current){t.s=template.slice();invalidate(t)}
 refresh();run()
}
function invalidate(t){
 if(t===current){pause();loaded=null}
 if(task?.t===t){task.w.terminate();task=null}
 t.out=null;t.error='';t.percent=0
}
function choose(t){
 pause();loaded=null;pos=0;current=t;mode=1
 sync();refresh();run()
}
$('drop').onclick=$('add').onclick=()=>$('files').click()
$('files').onchange=e=>{add(e.target.files);e.target.value=''}
window.ondragover=e=>{e.preventDefault();document.body.classList.add('drag')}
window.ondragleave=e=>{if(!e.relatedTarget)document.body.classList.remove('drag')}
window.ondrop=e=>{e.preventDefault();document.body.classList.remove('drag');add(e.dataTransfer.files)}
function add(files){
 for(let file of files)tracks.push({file,s:template.slice(),percent:0})
 if(!current&&tracks.length)choose(tracks[0]);else{refresh();run()}
}
function run(){
 if(task)return
 const pending=t=>t&&!t.out&&!t.error
 let t=pending(current)?current:tracks.find(pending)
 if(!t)return
 let w
 function finish(result){
 if(w&&task?.w!==w)return
 w?.terminate();task=null
 if(result.error)t.error=result.error;else t.out=result
 refresh();setTimeout(run,0)
 }
 try{
 w=new Worker(workerURL);task={w,t}
 w.onerror=e=>finish({error:e.message||'Engine unavailable. Try a current desktop browser.'})
 w.onmessage=({data})=>{
 if(w!==task?.w)return
 if(data.progress!=null){t.percent=data.progress;statusLine();return}
 finish(data)
 }
 w.postMessage({file:t.file,s:t.s});refresh()
 }catch(e){finish({error:e.message})}
}
function statusLine(){
 let t=current,o=t?.out
 if(task?.t)task.t.line.textContent='Rendering · '+task.t.percent+'%'
 $('info').textContent=o?'Original '+o.info[0].toFixed(1)+' → Master '+o.info[1].toFixed(1)+' LUFS  ·  '+o.info[2].toFixed(1)+' dBTP':t?.error||(t===task?.t?'Rendering locally · '+t.percent+'%':'Queued')
}
function refresh(){
 let t=current,o=t?.out
 $('landing').hidden=!!t;$('studio').hidden=!t
 if(!t){art();return}
 $('count').textContent=tracks.filter(x=>x.out).length+' / '+tracks.length+' ready'
 $('list').replaceChildren()
 tracks.forEach(x=>{
 let row=document.createElement('div'),b=document.createElement('button'),remove=document.createElement('button'),title=document.createElement('b')
 row.className='track'+(x===t?' active':'');title.textContent=x.file.name;b.title=x.file.name;b.onclick=()=>choose(x)
 x.line=document.createElement('small');x.line.textContent=x.out?'Ready · '+stamp(x.out.n/48000):x.error?'Check file':'Queued'
 b.append(title,x.line);remove.textContent='×';remove.setAttribute('aria-label','Remove '+x.file.name)
 remove.onclick=()=>{invalidate(x);tracks.splice(tracks.indexOf(x),1);if(x===current)choose(tracks[0]||null);else{refresh();run()}}
 row.append(b,remove);$('list').append(row)
 })
 $('titlebar').textContent=t.file.name;statusLine()
 for(let id of ['play','save',...modes])$(id).disabled=!o
 $('batch').disabled=packing||!tracks.some(x=>x.out)||tracks.some(x=>!x.out&&!x.error)
 $('batch').textContent=packing?'Packing…':tracks.some(x=>x.error)?'Download ready · ZIP':'Download all · ZIP'
 $('report').textContent=o?['Adaptive EQ · dB',o.info.slice(5,11).map((x,i)=>['Sub','Bass','Body','Mid','Presence','Air'][i]+' '+x.toFixed(1)).join('  /  '),'Peak compression · '+o.info.slice(11).map(x=>x.toFixed(1)).join(' / ')+' dB','Limiter · '+o.info[4].toFixed(1)+' dB   ·   Estimated peak '+o.info[2].toFixed(1)+' dBTP'].join('\n'):'Available after mastering.'
 mix(mode)
}
function mix(i){
 mode=i
 if(i===2&&!$('match').disabled)$('match').dataset.old=String($('match').checked)
 if(i===2)$('match').checked=true
 else if($('match').disabled)$('match').checked=$('match').dataset.old==='true'
 modes.forEach((id,j)=>{$(id).classList.toggle('on',i===j);$(id).setAttribute('aria-pressed',String(i===j))})
 $('match').disabled=i===2
 if(playing.length){
 const info=current.out.info,d=info[1]-info[0],equal=$('match').checked||i===2
 const gains=[(i===2?-1:i===0?1:0)*10**(equal?Math.min(0,d)/20:0),(i===0?0:1)*10**(equal?Math.min(0,-d)/20:0)]
 playing.forEach(({gain},k)=>gain.gain.setTargetAtTime(gains[k],ac.currentTime,.004))
 }
 draw()
}
modes.forEach((id,i)=>$(id).onclick=()=>mix(i))
$('match').onchange=()=>mix(mode)
function pause(){
 generation++;cancelAnimationFrame(frame)
 if(playing.length){pos=Math.max(0,ac.currentTime-origin);for(let {node} of playing)node.stop();playing=[]}
 $('play').textContent=''
}
async function play(){
 const o=current?.out;if(!o)return
 let token=++generation
 try{
 ac??=new AudioContext();await ac.resume();if(token!==generation)return
 $('play').textContent='…'
 if(!loaded){
 const buffers=[]
 for(let k=0;k<2;k++){
 let buffer=ac.createBuffer(2,o.n,48000)
 for(let c=0;c<2;c++){
 let samples=new Float32Array(await o.previews[k*2+c].arrayBuffer())
 if(token!==generation)return
 buffer.copyToChannel(samples,c)
 }
 buffers.push(buffer)
 }
 loaded=buffers
 }
 if(token!==generation)return
 if(pos>=o.n/48000)pos=0
 const when=ac.currentTime+.03;origin=when-pos
 playing=loaded.map(buffer=>{
 let node=ac.createBufferSource(),gain=ac.createGain();gain.gain.value=0;node.buffer=buffer;node.connect(gain).connect(ac.destination);node.start(when,pos);return {node,gain}
 })
 mix(mode);$('play').textContent='Ⅱ';tick()
 }catch(e){pause();$('info').textContent='Playback unavailable. '+e.message}
}
$('play').onclick=()=>playing.length?pause():play()
function tick(){if(!playing.length)return;pos=Math.max(0,ac.currentTime-origin);if(pos>=current.out.n/48000){pause();pos=0}else frame=requestAnimationFrame(tick);draw()}
function seek(seconds){
 if(!current?.out)return
 const active=playing.length;pause();pos=Math.min(current.out.n/48000,Math.max(0,seconds));if(active)play();draw()
}
$('wave').onclick=e=>seek(e.offsetX/$('wave').clientWidth*(current?.out?.n||0)/48000)
$('wave').onkeydown=e=>{if(e.key.startsWith('Arrow')){e.preventDefault();seek(pos+(e.key==='ArrowRight'?5:-5))}}
function stamp(n){return Math.floor(n/60)+':'+String(Math.floor(n%60)).padStart(2,'0')}
function draw(){
 const c=$('wave').getContext('2d'),o=current?.out,d=o?o.n/48000:0
 $('time').textContent=stamp(pos)+' / '+stamp(d)
 c.clearRect(0,0,1800,300);if(!d)return
 const peaks=o.peaks[mode]
 for(let j=0;j<450;j++){
 let h=0;for(let i=Math.floor(j*2048/450);i<(j+1)*2048/450;i++)h=Math.max(h,peaks[i])
 h=Math.max(1,Math.min(139,h*139))
 c.fillStyle=j<450*pos/d?'#f5f1ed':colors[mode];c.fillRect(j*4,150-h,3,2*h)
 }
 c.fillStyle='white';c.fillRect(pos/d*1800,0,3,300)
}
function bytes(n){let a=new Uint8Array(n),v=new DataView(a.buffer);return {a,w:(i,x)=>v.setUint16(i,x,true),l:(i,x)=>v.setUint32(i,x,true)}}
function nameOf(t){return t.file.name.replace(/\.[^.]+$/,'')+'-master.wav'}
function download(blob,name){
 let a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),60000)
}
$('save').onclick=()=>download(current.out.wav,nameOf(current))
$('batch').onclick=async()=>{const tracks=windowReady();packing=true;refresh();try{
 let files=[],directory=[],offset=0,size=0,table=new Uint32Array(256)
 for(let i=0;i<256;i++){let x=i;for(let j=0;j<8;j++)x=x&1?0xedb88320^(x>>>1):x>>>1;table[i]=x}
 for(let [i,t] of tracks.entries()){
 let data=new Uint8Array(await t.out.wav.arrayBuffer()),name=new TextEncoder().encode((i+1)+'-'+nameOf(t)),crc=-1
 for(let j=0;j<data.length;j++)crc=table[(crc^data[j])&255]^(crc>>>8)
 let h=bytes(30),c=bytes(46)
 h.l(0,0x04034b50);h.w(4,20);h.w(6,2048);h.w(12,33);h.l(14,~crc);h.l(18,data.length);h.l(22,data.length);h.w(26,name.length)
 c.l(0,0x02014b50);c.w(4,20);c.a.set(h.a.subarray(4),6);c.l(42,offset)
 files.push(h.a,name,new Blob([data]));directory.push(c.a,name);offset+=30+name.length+data.length;size+=46+name.length
 if(offset+size>=4294967295)return alert('Export smaller batches under 4 GB.')
 }
 let e=bytes(22);e.l(0,0x06054b50);e.w(8,tracks.length);e.w(10,tracks.length);e.l(12,size);e.l(16,offset)
 download(new Blob([...files,...directory,e.a],{type:'application/zip'}),'Track-Master-4000-masters.zip')
 }finally{packing=false;refresh()}
}
function windowReady(){return tracks.filter(t=>t.out).map(t=>({out:t.out,file:t.file}))}
if(location.protocol==='https:'||location.hostname==='localhost'||location.hostname==='127.0.0.1'){
 if('serviceWorker' in navigator&&document.querySelector('[rel=manifest]'))navigator.serviceWorker.register('./sw.js').catch(()=>{})
}
