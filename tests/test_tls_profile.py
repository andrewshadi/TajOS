"""Host-only integration test. Usage: python tests/test_tls_profile.py /path/to/host/libbearssl.a"""
import datetime as dt, pathlib, tempfile, sys, subprocess, socket, ssl, threading
from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives import hashes, serialization
base=pathlib.Path(__file__).resolve().parents[1]
now=dt.datetime.now(dt.timezone.utc)
def make_ca(name):
 k=rsa.generate_private_key(public_exponent=65537,key_size=2048); n=x509.Name([x509.NameAttribute(NameOID.COMMON_NAME,name)])
 c=x509.CertificateBuilder().subject_name(n).issuer_name(n).public_key(k.public_key()).serial_number(x509.random_serial_number()).not_valid_before(now-dt.timedelta(days=30)).not_valid_after(now+dt.timedelta(days=365)).add_extension(x509.BasicConstraints(ca=True,path_length=0),critical=True).sign(k,hashes.SHA256());return k,c
def make_leaf(ca,expired=False):
 k=rsa.generate_private_key(public_exponent=65537,key_size=2048);n=x509.Name([x509.NameAttribute(NameOID.COMMON_NAME,'localhost')]);ck,cc=ca
 c=x509.CertificateBuilder().subject_name(n).issuer_name(cc.subject).public_key(k.public_key()).serial_number(x509.random_serial_number()).not_valid_before(now-dt.timedelta(days=10)).not_valid_after(now+dt.timedelta(days=-1 if expired else 10)).add_extension(x509.BasicConstraints(ca=False,path_length=None),critical=True).add_extension(x509.SubjectAlternativeName([x509.DNSName('localhost')]),critical=False).sign(ck,hashes.SHA256());return k,c
with tempfile.TemporaryDirectory() as tmp:
 t=pathlib.Path(tmp); roots=t/'roots';roots.mkdir();ca=make_ca('TajTLS fixture root');(roots/'root.pem').write_bytes(ca[1].public_bytes(serialization.Encoding.PEM));
 with (t/'fixture_roots.h').open('w') as f:subprocess.run([sys.executable,str(base/'port/gen_roots.py'),str(roots)],stdout=f,check=True)
 subprocess.run(['gcc','-O2','-I'+str(base/'port'),'-I'+str(base/'vendor/bearssl/inc'),'-I'+str(t),str(base/'tests/tls_host.c'),sys.argv[1],'-o',str(t/'client')],check=True)
 def check(label,leaf,name,expected):
  k,c=leaf;(t/'cert.pem').write_bytes(c.public_bytes(serialization.Encoding.PEM));(t/'key.pem').write_bytes(k.private_bytes(serialization.Encoding.PEM,serialization.PrivateFormat.PKCS8,serialization.NoEncryption()));ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.minimum_version=ctx.maximum_version=ssl.TLSVersion.TLSv1_2;ctx.load_cert_chain(t/'cert.pem',t/'key.pem');s=socket.socket();s.bind(('127.0.0.1',0));s.listen();s.settimeout(8)
  def server():
   try:
    conn,_=s.accept();conn.settimeout(5)
    with ctx.wrap_socket(conn,server_side=True) as sock:
     sock.recv(2048);sock.sendall(b'HTTP/1.0 200 OK\r\nContent-Length: 11\r\n\r\nTajTLS test');sock.unwrap().close()
   except (OSError,ssl.SSLError):pass
   finally:s.close()
  th=threading.Thread(target=server);th.start();r=subprocess.run([str(t/'client'),str(s.getsockname()[1]),name],capture_output=True,text=True,timeout=10);th.join();print(label,r.returncode,r.stdout.strip());assert (r.returncode==0)==expected
 check('trusted valid certificate',make_leaf(ca),'localhost',True)
 check('wrong hostname',make_leaf(ca),'wrong.local',False)
 check('untrusted CA',make_leaf(make_ca('Untrusted CA')),'localhost',False)
 check('expired certificate',make_leaf(ca,True),'localhost',False)
