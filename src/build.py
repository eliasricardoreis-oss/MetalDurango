import base64
d='z/node_modules/7z-wasm/'
js=open(d+'7zz.umd.js').read(); assert '</script' not in js
js+='\nconst WASM="%s";'%base64.b64encode(open(d+'7zz.wasm','rb').read()).decode()
open('Payload/MetalDurango.app/ui.html','w').write(open('ui.html').read().replace('/*7Z*/',js))
open('Payload/MetalDurango.app/7zip-License.txt','w').write(open(d+'License.txt').read()+open(d+'unRarLicense.txt').read())
