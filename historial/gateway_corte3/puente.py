from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
import json,secrets,threading,time,socket,webbrowser
ROOT=Path(__file__).resolve().parent
PORT=8765
HOSTKEY=secrets.token_urlsafe(24)
PIN=secrets.token_hex(4)
lock=threading.Lock()
S=dict(owner='',phone='',seen=0,pc=0,cmd=None,status='PC local',result='',seq=0)
def revoke():
    S.update(owner='',phone='',cmd=None,status='PC local',result='')
def expire(now):
    if S['owner'] and (now-S['pc']>2 or S['phone'] and now-S['seen']>2):revoke()
def api(path,data,key,local):
    now=time.monotonic()
    with lock:
        expire(now)
        if path in ('/grant','/release','/poll'):
            if not local or not secrets.compare_digest(key,HOSTKEY):raise ValueError('Solo PC')
            if path=='/grant':
                revoke();S.update(owner=secrets.token_hex(12),pc=now);return {'epoch':S['owner']}
            if data.get('epoch')!=S['owner'] or not S['owner']:raise ValueError('Control móvil cerrado')
            if path=='/release':revoke();return {}
            S.update(pc=now,status=str(data.get('status',''))[:200],result=str(data.get('result',''))[:200])
            cmd=S['cmd'];S['cmd']=None
            return {'cmd':cmd,'phone':bool(S['phone'])}
        if path=='/join':
            if key!=PIN or not S['owner'] or S['phone']:raise ValueError('Revisa el código, habilita Celular en PC o libera la sesión anterior')
            S.update(phone=secrets.token_urlsafe(18),seen=now);return {'token':S['phone']}
        if not S['phone'] or not secrets.compare_digest(key,S['phone']):raise ValueError('Sesión cerrada; vuelve a seleccionar Celular en la PC')
        S['seen']=now
        if path=='/cmd':
            op=data.get('op')
            if op not in ('manual','follow','stop','off'):raise ValueError('Acción desconocida')
            if op=='manual' and (data.get('u') not in (1,2,3,4) or not all(type(data.get(k)) in (int,float) and -15<=data[k]<=15 for k in ('a','b'))):raise ValueError('Unidad/ángulo inválido')
            if op=='follow' and (data.get('filter') not in 'none ema mean butter median rate trapezoid scurve spring pd'.split() or data.get('gain') not in ('0.2','0.5','1') or data.get('path') not in ('eight','circle','step','camera')):raise ValueError('Configuración inválida')
            if S['cmd'] and (S['cmd']['op']=='off' or op not in ('stop','off')):raise ValueError('Orden pendiente')
            S['seq']+=1;S['cmd']=dict(data,n=S['seq'])
        elif path!='/beat':raise ValueError('Ruta desconocida')
        return {'status':S['status'],'result':S['result'],'seq':S['seq']}
class H(BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def local(self):return self.client_address[0]=='127.0.0.1' and self.headers.get('Host')==f'127.0.0.1:{PORT}'
    def sendbody(self,body,mime,code=200):
        self.send_response(code);self.send_header('Content-Type',mime);self.send_header('Cache-Control','no-store');self.send_header('Content-Length',str(len(body)));self.end_headers();self.wfile.write(body)
    def do_GET(self):
        if self.path=='/pc' and self.local():body=(ROOT/'PC.html').read_text(encoding='utf8').replace('__HOSTKEY__',HOSTKEY)
        elif self.path=='/':body=(ROOT/'Celular.html').read_text(encoding='utf8')
        else:return self.send_error(404)
        self.sendbody(body.encode(),'text/html; charset=utf-8')
    def do_POST(self):
        try:
            if self.headers.get('Origin')!='http://'+self.headers.get('Host','') or self.headers.get('Content-Type')!='application/json':raise ValueError('Origen incorrecto')
            n=int(self.headers.get('Content-Length','0'))
            if not 0<n<1024:raise ValueError('Solicitud inválida')
            result=api(self.path,json.loads(self.rfile.read(n)),self.headers.get('X-Key',''),self.local());code=200
        except (ValueError,TypeError,AttributeError) as e:result={'error':str(e)};code=400
        self.sendbody(json.dumps(result).encode(),'application/json',code)
if __name__=='__main__':
    server=ThreadingHTTPServer(('',PORT),H)
    print('PC: http://127.0.0.1:8765/pc\nCelular: http://IP-WIFI-DE-LA-PC:8765\nCódigo:',PIN,flush=True)
    for ip in socket.gethostbyname_ex(socket.gethostname())[2]:
        if not ip.startswith('127.'):print('Posible dirección para el celular: http://'+ip+':8765')
    webbrowser.open('http://127.0.0.1:8765/pc');server.serve_forever()
