# Frames of a gif beside each other in one picture, read by nothing but python: a strip to look at where there is no ffmpeg
#   python bsh/tools/gif_frames.py <gif> <out.png> <columns> <frame>.. | every <n>
#   every: round the middle, where a player is
import sys,struct,zlib
b=open(sys.argv[1],'rb').read(); cols=int(sys.argv[3]); every=int(sys.argv[5]) if sys.argv[4]=="every" else 0; want=[] if every else [int(x) for x in sys.argv[4:]]
w,h,f=struct.unpack('<HHB',b[6:11]); p=13; pal=None
if f&128: n=2<<(f&7); pal=b[p:p+3*n]; p+=3*n
canvas=bytearray(w*h*3); out={}; k=0; trans=None; delay=0
def lzw(m,d):
    clear=1<<m; end=clear+1; size=m+1; t=[bytes([i]) for i in range(clear)]+[b'',b'']; r=bytearray(); acc=bits=0; prev=None
    for c in d:
        acc|=c<<bits; bits+=8
        while bits>=size:
            code=acc&((1<<size)-1); acc>>=size; bits-=size
            if code==clear: t=t[:clear+2]; size=m+1; prev=None; continue
            if code==end: return r
            if prev is None: e=t[code]
            else:
                e=t[code] if code<len(t) else prev+prev[:1]
                if len(t)<4096: t.append(prev+e[:1])
                if len(t)==(1<<size) and size<12: size+=1
            r+=e; prev=e
    return r
while p<len(b) and b[p]!=0x3b:
    if b[p]==0x21:
        if b[p+1]==0xf9:
            trans=b[p+6] if b[p+3]&1 else None
        p+=2
        while b[p]: p+=b[p]+1
        p+=1
    elif b[p]==0x2c:
        x,y,iw,ih,g=struct.unpack('<HHHHB',b[p+1:p+10]); p+=10; q=pal
        if g&128: n=2<<(g&7); q=b[p:p+3*n]; p+=3*n
        m=b[p]; p+=1; d=bytearray()
        while b[p]: d+=b[p+1:p+1+b[p]]; p+=b[p]+1
        p+=1
        if every and k%every==0: want.append(k)
        if every or k<=max(want):
            r=lzw(m,d)
            for j in range(ih):
                o=((y+j)*w+x)*3
                for i in range(iw):
                    c=r[j*iw+i]
                    if c!=trans: canvas[o+i*3:o+i*3+3]=q[c*3:c*3+3]
            if k in want: out[k]=bytes(canvas)
        k+=1
    else: break
print('frames',k,w,h)
want=[x for x in want if x in out]; rows=(len(want)+cols-1)//cols; gw,gh=w,h
if every: w=h=gh//2
l,t=(gw-w)//2,(gh-h)//2; img=bytearray(rows*h*cols*w*3)
for n,x in enumerate(want):
    for j in range(h):
        o=((n//cols*h+j)*cols*w+n%cols*w)*3; img[o:o+w*3]=out[x][((t+j)*gw+l)*3:((t+j)*gw+l+w)*3]
raw=b''.join(b'\0'+bytes(img[j*cols*w*3:(j+1)*cols*w*3]) for j in range(rows*h))
ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',cols*w,rows*h,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw,1))+ch(b'IEND',b''))
