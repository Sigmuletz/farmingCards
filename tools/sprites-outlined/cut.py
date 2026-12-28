"""Cuts the sprites out of the pictures from ComfyUI and saves them in assets/sprites-outlined.

  python cut.py COMFYUI/output/farm_krea2/raw [items/bread ...]    these entries of sprites.py, or all

picks.json says which version of each to use, 0 if it isn't in there. Also saves cut-preview.png
in the current folder. Needs Pillow, NumPy and SciPy.
"""
import glob, json, os, sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as nd
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sprites import ROWS, ROW_SPRITES, ONE, SCENES
HERE = Path(__file__).parent; RAW = Path(sys.argv[1] if len(sys.argv) > 1 else "."); OUT = HERE.parent.parent/"assets/sprites-outlined"
PICKS = json.loads((HERE/"picks.json").read_text()) if (HERE/"picks.json").exists() else {}
STAND = ("crops/", "items/wheat", "items/corn", "items/carrot", "items/apple", "items/cherry", "items/wood", "items/fiber", "items/dandelion", "items/flour", "items/bread")
BASE = {**{k: 1000+i*10 for i, k in enumerate(ROWS)}, **{k: 2000+i*10 for i, k in enumerate(ONE)}, **{k: 3000+i*10 for i, k in enumerate(SCENES)}}

def raw(name, off=None):
    s = BASE[name] + (PICKS.get(name, 0) if off is None else off)
    f = sorted(glob.glob(str(RAW/f"{name.replace('/','_')}_s{s}_*.png")))
    return Image.open(f[-1]).convert("RGB") if f else None

def block(a):
    """Side of the square pixels that the model drew, from the spacing of strong edges."""
    best = []
    for ax in (0, 1):
        e = np.abs(np.diff(a.astype(float), axis=ax)).sum(-1).sum(1-ax); e = e - e.mean()
        f = np.abs(np.fft.rfft(e, 8192)); q = np.arange(len(f))/8192
        p = np.arange(5, 16.01, .05); best.append([f[int(round(8192/x))] + .5*f[int(round(2*8192/x))] for x in p])
    return p[np.argmax(np.sum(best, 0))]

GAPS = ('buildings/warehouse-building', 'buildings/seed-vault-building', 'buildings/well', 'items/cherry', 'items/dandelion', 'items/wood')  # Not crops, but you can look through them

def mask(a, gaps):
    """True where the picture is not background. The background is what touches the border, plus big enclosed gaps of the same color."""
    b = np.concatenate([a[:8].reshape(-1, 3), a[-8:].reshape(-1, 3), a[:, :8].reshape(-1, 3), a[:, -8:].reshape(-1, 3)]).astype(int)
    bg = np.median(b, 0); d = np.abs(a.astype(int)-bg).max(-1)
    near = d < 26
    lab, n = nd.label(near); edge = np.unique(np.r_[lab[0], lab[-1], lab[:, 0], lab[:, -1]]); edge = edge[edge > 0]
    out = np.isin(lab, edge)
    size = np.bincount(lab.ravel()); mean = nd.mean(d, lab, range(n+1))
    holes = [i for i in range(1, n+1) if gaps and i not in edge and size[i] > 24 and mean[i] < 16]
    return ~(out | np.isin(lab, holes))

def native(a, m, p):
    """Shrinks a cut-out so that each drawn square becomes one pixel."""
    h, w = m.shape; H, W = max(1, round(h/p)), max(1, round(w/p)); r = np.zeros((H, W, 4), np.uint8)
    for y in range(H):
        for x in range(W):
            ys = slice(int((y+.2)*h/H), max(int((y+.2)*h/H)+1, int((y+.8)*h/H))); xs = slice(int((x+.2)*w/W), max(int((x+.2)*w/W)+1, int((x+.8)*w/W)))
            if m[ys, xs].mean() >= .5: r[y, x, :3] = np.median(a[ys, xs][m[ys, xs]], 0); r[y, x, 3] = 255
    return r

def unshadow(n, rows=4):
    """Drops the pale shadow on the ground under a sprite."""
    c = n[..., :3].astype(int); pale = (c.min(-1) > 100) & (c[..., 0]-c[..., 2] < 95) & (c[..., 0] > 150); pale[:-rows] = False
    n = n.copy(); n[pale] = 0; ys, xs = np.where(n[..., 3] > 0); return n[ys.min():ys.max()+1, xs.min():xs.max()+1]

def bury(n):
    """Leaves only the shoulder of a ripe carrot above the ground."""
    c = n[..., :3].astype(int); orange = (n[..., 3] > 0) & (c[..., 0] > 190) & (c[..., 1] < 170) & (c[..., 2] < 90)
    top = np.where(orange.sum(1) >= 5)[0][0]; return n[:top+max(5, (len(n)-top)*2//5)]

def crop(a, m):
    ys, xs = np.where(m); s = np.s_[ys.min():ys.max()+1, xs.min():xs.max()+1]; return a[s], m[s]

def clean(m, keep=.02):
    lab, n = nd.label(m, np.ones((3, 3))); size = np.bincount(lab.ravel()); size[0] = 0
    return np.isin(lab, np.where(size > keep*size.max())[0])

def put(n, w, h, stand):
    """Icon of 128x128 with the sprite drawn w x h."""
    big = Image.fromarray(n).resize((n.shape[1]*8, n.shape[0]*8), Image.Resampling.NEAREST)
    s = np.asarray(big.convert("RGBa").resize((w, h), Image.Resampling.BOX).convert("RGBA")).copy()
    al = s[..., 3].astype(int); s[..., 3] = np.clip((al-64)*2, 0, 255)
    im = Image.new("RGBA", (128, 128)); im.paste(Image.fromarray(s), ((128-w)//2, 120-h if stand else (128-h)//2)); return im

def fit(n, W, H): k = min(W/n.shape[1], H/n.shape[0]); return max(1, round(n.shape[1]*k)), max(1, round(n.shape[0]*k))

def steel(n):
    """Colors a grey blade blue, like the iron axe."""
    c = n[..., :3].astype(int); L = c.mean(-1); grey = (c.max(-1)-c.min(-1) < 48) & (c[..., 2]+12 >= c[..., 0]) & (L > 60) & (n[..., 3] > 0)
    n = n.copy()
    for i, stops in enumerate(((30, 62, 170), (48, 126, 226), (92, 178, 246))): n[..., i][grey] = np.interp(L[grey], (60, 150, 235), stops)
    return n

def parts(m, count):
    """Splits a row into its sprites at the widest empty columns."""
    c = m.any(0); xs = np.where(c)[0]; lab, n = nd.label(~c); gaps = [(np.sum(lab == i), np.where(lab == i)[0]) for i in range(1, n+1)]
    gaps = sorted([g for g in gaps if xs[0] < g[1][0] < xs[-1]], key=lambda g: -g[0])[:count-1]
    cuts = sorted(int(g[1].mean()) for g in gaps); return list(zip([0]+cuts, cuts+[m.shape[1]]))

def make(name, off=None):
    im = raw(name, off)
    if im is None: return {}
    if name in SCENES:
        size = {"plot/sky": (186, 216), "plot/sky-sunny": (186, 216), "plot/ground-dry": (186, 66), "plot/ground-wet": (186, 66), "board/grass": (1600, 976)}[name]
        return {name: im.resize(size, Image.Resampling.LANCZOS).quantize(128, dither=Image.Dither.NONE)}
    a = np.asarray(im); m = clean(mask(a, (name.startswith('crops/') and name != 'crops/cherry') or name in GAPS), .004 if name in ROWS else .02); p = 2 if name.startswith('buildings/') else block(a)  # Buildings are drawn with finer squares
    if name in ONE:
        n = native(*crop(a, m), p); st = name.startswith(STAND) and not name.endswith(("-seed", "-hat"))
        w, h = fit(n, 120, 108 if st else 120); print(name, "block %.2f" % p, "native", n.shape[1::-1]); return {name: put(n, w, h, st)}
    crops_ = name.startswith("crops/"); names = [f"{name}-{i}" for i in range(1, 6)] if crops_ else [("people/" if name == "people" else "tools/" if name == "tools" else "items/")+s for s in ROW_SPRITES[name]]
    ps = parts(m, len(names))
    if len(ps) != len(names): print("!!", name, "has", len(ps), "parts"); return {}
    ns = [native(*crop(a[:, l:r], clean(m[:, l:r], .05)), p) for l, r in ps]; print(name, "block %.2f" % p, [n.shape[1::-1] for n in ns])
    if crops_ or name == 'people': ns = [unshadow(n) for n in ns]
    if name == 'crops/carrot': ns[4] = bury(ns[4])
    out = {}
    if name in ("people",) or crops_: k = min(120/max(n.shape[1] for n in ns), (108 if crops_ else 122)/max(n.shape[0] for n in ns))
    for s, n in zip(names, ns):
        if name == "people" or crops_:
            f = max(k, 36/n.shape[0]) if crops_ else k; w, h = round(n.shape[1]*f), round(n.shape[0]*f)
            im = put(n, w, h, True)
            if name == "people": im = Image.fromarray(np.roll(np.asarray(im), 5, 0))
            out[s] = im
        else:
            if s == "tools/iron-hoe": n = steel(n)
            out[s] = put(n, *fit(n, *((104, 104) if name == 'seeds' else (118, 118))), False)
    return out

def sheet(sprites, path, cell=140, cols=12, zoom=1):
    names = list(sprites); S = Image.new("RGBA", (cell*cols, cell*-(-len(names)//cols)), (112, 160, 84, 255))
    for i, k in enumerate(names):
        im = sprites[k]; im = (im if im.size == (128, 128) else im.resize((128, 128))).convert("RGBA"); S.alpha_composite(im, (i%cols*cell+6, i//cols*cell+6))
    S.convert("RGB").save(path)

if __name__ == "__main__":
    if len(sys.argv) < 2: sys.exit(__doc__)
    all_ = {}
    for k in sys.argv[2:] or BASE:
        new = make(k); all_.update(new)
        if not new: print("!!", k, "has no picture for this version")
    for k, im in all_.items(): (OUT/k).parent.mkdir(parents=True, exist_ok=True); im.save(OUT/f"{k}.png", optimize=True)
    sheet(all_, "cut-preview.png"); print(len(all_), "sprites")
