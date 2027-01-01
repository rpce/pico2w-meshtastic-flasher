
// ---- Logowanie bez wysylania hasla: SHA-256 / HMAC / PBKDF2 w przegladarce (bez HTTPS nie ma crypto.subtle) ----
const SK=new Uint32Array([0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2]);
function sha256(m){
  const l=m.length,n=((l+72)>>6)<<6,b=new Uint8Array(n);b.set(m);b[l]=0x80;
  const dv=new DataView(b.buffer);dv.setUint32(n-4,(l*8)>>>0);dv.setUint32(n-8,Math.floor(l/536870912));
  const h=new Uint32Array([0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19]),w=new Uint32Array(64);
  for(let o=0;o<n;o+=64){
    for(let i=0;i<16;i++)w[i]=dv.getUint32(o+i*4);
    for(let i=16;i<64;i++){const a=w[i-15],c=w[i-2];
      w[i]=(w[i-16]+(((a>>>7)|(a<<25))^((a>>>18)|(a<<14))^(a>>>3))+w[i-7]+(((c>>>17)|(c<<15))^((c>>>19)|(c<<13))^(c>>>10)))|0;}
    let A=h[0],B=h[1],C=h[2],D=h[3],E=h[4],F_=h[5],G=h[6],H=h[7];
    for(let i=0;i<64;i++){
      const t1=(H+(((E>>>6)|(E<<26))^((E>>>11)|(E<<21))^((E>>>25)|(E<<7)))+((E&F_)^(~E&G))+SK[i]+w[i])|0;
      const t2=((((A>>>2)|(A<<30))^((A>>>13)|(A<<19))^((A>>>22)|(A<<10)))+((A&B)^(A&C)^(B&C)))|0;
      H=G;G=F_;F_=E;E=(D+t1)|0;D=C;C=B;B=A;A=(t1+t2)|0;}
    h[0]+=A;h[1]+=B;h[2]+=C;h[3]+=D;h[4]+=E;h[5]+=F_;h[6]+=G;h[7]+=H;}
  const out=new Uint8Array(32),ov=new DataView(out.buffer);for(let i=0;i<8;i++)ov.setUint32(i*4,h[i]);return out;}
function hmac(k,m){ if(k.length>64)k=sha256(k);
  const ip=new Uint8Array(64+m.length),op=new Uint8Array(96);
  for(let i=0;i<64;i++){const x=i<k.length?k[i]:0;ip[i]=x^0x36;op[i]=x^0x5c;}
  ip.set(m,64);op.set(sha256(ip),64);return sha256(op);}
function pbkdf(pw,salt){ const s=new Uint8Array(salt.length+4);s.set(salt);s[salt.length+3]=1;
  let u=hmac(pw,s);const t=u.slice();
  for(let i=1;i<10000;i++){u=hmac(pw,u);for(let j=0;j<32;j++)t[j]^=u[j];} return t;}
const TE=s=>new TextEncoder().encode(s), HX=b=>Array.from(b,x=>x.toString(16).padStart(2,'0')).join(''),
      UH=s=>new Uint8Array(s.match(/../g).map(x=>parseInt(x,16))), RND=n=>crypto.getRandomValues(new Uint8Array(n));
// nowe haslo: sol + skrot liczone tutaj, skrot zaszyfrowany kluczem sesji (haslo nie idzie siecia)
function nowyTok(haslo){
  const k=sessionStorage.getItem('pk'); if(!k) throw new Error('{{Zaloguj sie ponownie (brak klucza sesji)||Log in again (no session key)}}');
  const sol=HX(RND(16)), hs=pbkdf(TE(haslo),UH(sol)), m=hmac(UH(k),TE('zmiana:'+sol)), x=new Uint8Array(32);
  for(let i=0;i<32;i++)x[i]=hs[i]^m[i];
  try{ localStorage.setItem('solN_'+(sessionStorage.getItem('pid')||''),sol); }catch(e){}
  return {tok_sol:sol,tok_hash_x:HX(x),tok_len:String(haslo.length)};}
async function zaloguj(){
  const t=document.getElementById('pw').value, e=document.getElementById('lerr');
  e.textContent='{{Logowanie...||Logging in...}}';
  const r0=await fetch('/hello',{credentials:'same-origin'}); const h=await r0.text();
  if(r0.status!=200){ e.textContent=h; return; }
  const sol=(h.match(/sol=([0-9a-f]+)/)||[])[1], np=(h.match(/np=([0-9a-f]+)/)||[])[1];
  const pid=(h.match(/id=([0-9a-f]+)/)||[])[1]||''; sessionStorage.setItem('pid',pid);
  let zn=null; try{ zn=localStorage.getItem('sol_'+pid); }catch(x){}
  let zm=null; try{ zm=localStorage.getItem('solN_'+pid); }catch(x){}
  if(zn&&zn!=sol&&zm!=sol&&!confirm('{{UWAGA: Pico ||WARNING: Pico }}'+pid+'{{ ma inna sol hasla niz ostatnio.\nJesli nie zmieniales hasla, to moze byc podstawione urzadzenie - nie loguj sie.\nKontynuowac?|| has a different password salt than last time.\nIf you did not change the password, it may be a substituted device - do not log in.\nContinue?}}')){ e.textContent='{{Przerwano||Aborted}}'; return; }
  const nc=HX(RND(16)), K=hmac(pbkdf(TE(t),UH(sol)),TE('K:'+np+':'+nc)), P=HX(hmac(K,TE('login')));
  const r=await fetch('/auth2',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:new URLSearchParams({nc:nc,p:P,k:'strona'})});
  const odp=await r.text();
  if(r.status!=200){ e.textContent=odp||'{{Zle haslo||Wrong password}}'; return; }
  if((odp.match(/pico=([0-9a-f]+)/)||[])[1]!=HX(hmac(K,TE('pico')))){ e.textContent='{{Odpowiedz nie pochodzi od tego Pico!||Reply does not come from this Pico!}}'; return; }
  sessionStorage.setItem('pk',HX(K)); sessionStorage.setItem('sid',(odp.match(/sid=([0-9a-f]+)/)||[])[1]||''); sessionStorage.setItem('sol',sol);
  try{ localStorage.setItem('sol_'+pid,sol); }catch(x){}
  if(odp.indexOf('stan=ZMIEN')>=0) sessionStorage.setItem('zmien','1');
  e.textContent='{{Zalogowano, wczytuje strone...||Logged in, loading page...}}'; location.replace('/p'+location.hash);
}
