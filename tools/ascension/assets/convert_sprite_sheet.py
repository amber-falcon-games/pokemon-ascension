"""Convert a generated sprite sheet (flat magenta background, frames in one row) into a GBA
overworld sheet: each frame scaled to HEIGHT game pixels tall (26: a standard NPC's height; the owner's
playtest found 32 too big), every pixel the most common colour of
its cell from one shared palette (k-means, GBA 5-bit, near duplicates merged; index 0 transparent),
centred on the head in 32x32 frames, feet on the bottom row. Used for asset A02 (Volo). Paths and frame columns are set
below; check the result on screen.
Usage: python3 -I tools/ascension/assets/convert_sprite_sheet.py  (run from the folder holding src.png)
"""
from PIL import Image
import numpy as np
rng=np.random.default_rng(1)
HEIGHT=26
A=np.array(Image.open('src.png').convert('RGB')).astype(float)
R,G,B=A[:,:,0],A[:,:,1],A[:,:,2]
bgmask=((R-G)>50)&((B-G)>50)          # magenta and its anti-aliased fringe
segs=[(18, 243), (263, 483), (502, 722), (741, 966), (985, 1206), (1222, 1435), (1459, 1672), (1694, 1920), (1934, 2160)]
fg=A[~bgmask].reshape(-1,3); samp=fg[rng.choice(len(fg),60000,replace=False)]
def kmeans(k):
    C=[samp[rng.integers(len(samp))]]
    for _ in range(k-1):
        d=np.min(((samp[:,None,:]-np.array(C)[None])**2).sum(-1),1); C.append(samp[rng.choice(len(samp),p=d/d.sum())])
    C=np.array(C)
    for it in range(40):
        lab=np.argmin(((samp[:,None,:]-C[None])**2).sum(-1),1)
        C=np.array([samp[lab==j].mean(0) if (lab==j).any() else C[j] for j in range(k)])
    return C
C=kmeans(15)
C=np.clip(np.round(C/8)*8,0,248)
# merge near duplicates
keep=[]
for c in C[np.argsort(C.sum(1))]:
    if all(np.abs(c-k).sum()>36 for k in keep): keep.append(c)
pal=np.array(keep); print(len(pal),[tuple(int(v) for v in c) for c in pal])
def nearest(c): return np.argmin(((pal[None,:,:]-c[:,None,:])**2).sum(-1),axis=1)
frames=[]
for (x0,x1) in segs:
    sub=bgmask[:,x0:x1]; ys=np.where((~sub).any(1))[0]; y0,y1=ys[0],ys[-1]+1
    s=(y1-y0)/float(HEIGHT); w=int(round((x1-x0)/s))
    out=np.zeros((HEIGHT,w),int)
    for r in range(HEIGHT):
        for c in range(w):
            ya,yb=int(y0+r*s),int(y0+(r+1)*s); xa,xb=int(x0+c*s),int(x0+(c+1)*s)
            cell=A[ya:yb,xa:xb].reshape(-1,3); m=bgmask[ya:yb,xa:xb].reshape(-1)
            if m.mean()>0.5: continue
            out[r,c]=np.bincount(nearest(cell[~m]),minlength=len(pal)).argmax()+1
    frames.append(out)
sheet=np.zeros((32,32*9),int)
for i,f in enumerate(frames):
    cols=np.where((f[:HEIGHT*3//8]>0).any(0))[0]; off=int(round(15.5-(cols[0]+cols[-1])/2))
    for c in range(f.shape[1]):
        if 0<=c+off<32: sheet[32-HEIGHT:,i*32+c+off]=f[:,c]
palette=[(255,0,255)]+[tuple(int(v) for v in p) for p in pal]
palette+= [(0,0,0)]*(16-len(palette))
img=Image.fromarray(sheet.astype(np.uint8),'P'); flat=[]
for p in palette: flat.extend(p)
img.putpalette(flat+[0]*(768-len(flat))); img.save('volo.png',transparency=0)
img.convert('RGB').resize((288*4,128),Image.NEAREST).save('volo_x4.png')
print('colours used',len(np.unique(sheet))-1)
