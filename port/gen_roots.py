from pathlib import Path
from cryptography import x509
from cryptography.hazmat.primitives.asymmetric import rsa,ec
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
import sys
paths=sorted(Path(sys.argv[1]).glob('*.pem'))
print('/* Generated from the included public CA certificates. */')
entries=[]
for i,p in enumerate(paths):
 c=x509.load_pem_x509_certificate(p.read_bytes()); k=c.public_key(); dn=c.subject.public_bytes()
 def arr(n,b):
  print('static unsigned char '+n+'[]={'+','.join(hex(v) for v in b)+'};'); return n
 d=arr(f'dn{i}',dn)
 if isinstance(k,rsa.RSAPublicKey):
  q=k.public_numbers(); n=arr(f'n{i}',q.n.to_bytes((q.n.bit_length()+7)//8,'big')); e=arr(f'e{i}',q.e.to_bytes((q.e.bit_length()+7)//8,'big')); key=f'BR_KEYTYPE_RSA,{{.rsa={{{n},sizeof {n},{e},sizeof {e}}}}}'
 elif isinstance(k,ec.EllipticCurvePublicKey):
  curve={'secp256r1':'BR_EC_secp256r1','secp384r1':'BR_EC_secp384r1','secp521r1':'BR_EC_secp521r1'}.get(k.curve.name)
  if not curve: continue
  q=arr(f'q{i}',k.public_bytes(Encoding.X962,PublicFormat.UncompressedPoint));key=f'BR_KEYTYPE_EC,{{.ec={{{curve},{q},sizeof {q}}}}}'
 else: continue
 entries.append(f'{{{{{d},sizeof {d}}},BR_X509_TA_CA,{{{key}}}}}')
print('static const br_x509_trust_anchor taj_roots[]={'+',\n'.join(entries)+'};')
