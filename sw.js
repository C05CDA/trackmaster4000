const prefix='tm4000:'+self.registration.scope+':',key=prefix+'d24ab2b708e54760'
const files=['./','./index.html','./manifest.webmanifest','./icon192.png','./icon512.png']
self.oninstall=e=>e.waitUntil(caches.open(key).then(cache=>cache.addAll(files)))
self.onactivate=e=>e.waitUntil(caches.keys().then(keys=>Promise.all(keys.filter(k=>k.startsWith(prefix)&&k!==key).map(k=>caches.delete(k)))).then(()=>self.clients.claim()))
self.onfetch=e=>{
 if(e.request.method==='GET'&&files.some(f=>new URL(f,self.registration.scope).href===e.request.url))
 e.respondWith(caches.open(key).then(c=>c.match(e.request)).then(r=>r||fetch(e.request)))
}
