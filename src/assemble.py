from pathlib import Path
import base64,hashlib
read=lambda f:Path(f).read_text()
licenses='\n'.join(f.name+'\n'+f.read_text() for f in sorted(Path('licenses').glob('*')))
app=read('app.js').replace('LICENSE_TEXT',base64.b64encode(licenses.encode()).decode())
worker=(read('module.js')+'\n'+read('worker.js')).replace('</script','<\\/script')
html=read('template.html').replace('FONT_DATA',base64.b64encode(Path('orbitron.ttf').read_bytes()).decode()).replace('/*ENGINE*/',worker).replace('/*APP*/',app)
Path('Track-Master-4000.html').write_text(html)
Path('../index.html').write_text(html.replace('<!--manifest-->','<link rel="manifest" href="./manifest.webmanifest"><link rel="icon" href="./icon192.png">'))
Path('../sw.js').write_text(read('sw-template.js').replace('VERSION_HASH',hashlib.sha256(html.encode()).hexdigest()[:16]))
