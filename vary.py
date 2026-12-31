"""Change the geometry of one turn or displace one tile. No letter assignments."""
from encode import blocks
from pathlib import Path
import sys,collections
def get(s):
    return [tuple((ord(t[i])-65)*15+ord(t[i+1])-65 for i in range(0,len(t),3))for t in s.split()]
def put(ms):
    return ' '.join(''.join(chr(65+p//15)+chr(65+p%15)+'.'for p in sorted(m))for m in ms)
def axis(p):
    r,c=divmod(p,15)
    return [q for q in (p-1,p+1,p-15,p+15) if 0<=q<225 and abs(q//15-r)+abs(q%15-c)==1]
def line(q,d):
    return (0<=q<225) and (d==15 or q%15!=14)
def valid(ms):
    occ=set()
    for m in ms:
        if not m:continue
        if not occ and 112 not in m:return False
        if occ and not any(q in occ for p in m for q in axis(p)):return False
        occ.update(m)
        if len(m)>1:
            d=1 if min(m)//15==max(m)//15 else 15
            if any(p not in occ for p in range(min(m),max(m)+1,d)):return False
    return True
def varied(ms):
    # Keep all bingo placements and the long columns, yet move any other
    # support square. Insert after each change to one of its neighbors.
    for i,m in enumerate(ms):
        if len(m)>6:continue
        for p in m:
            if p%15 in (0,7,14):continue
            reduced=[list(x)for x in ms]
            reduced[i].remove(p)
            reduced=[a for a in reduced if a]
            if not valid(reduced):continue
            times={q:j for j,turn in enumerate(reduced) for q in turn}
            for q in range(225):
                if q in times:continue
                for j in sorted(set(times[a] for a in axis(q)if a in times)):
                    yield reduced[:j+1]+[[q]]+reduced[j+1:]
                # Also try adding a tile to a short move in the same line.
                for j,t in enumerate(reduced):
                    if len(t)>=7:continue
                    if not all(a//15==q//15 for a in t) and not all(a%15==q%15 for a in t):continue
                    if min(abs(a-q) for a in t)>60:continue
                    trial=reduced[:j]+[t+[q]]+reduced[j+1:]
                    if valid(trial):yield trial
    # Move an opening eight-letter setup along the central column.
    if len(ms[1])==7 and set(ms[1]+ms[2])==set(range(7,225,15))-{112}:
        for r in range(1,7):
            stem=tuple(15*y+7 for y in range(r,r+8)if y!=7)
            final=tuple(sorted(set(ms[1]+ms[2])-set(stem)))
            yield ms[:1]+[stem,final]+ms[3:]
if __name__=='__main__':
    src=Path(sys.argv[1]);ms=get(blocks(src.read_text().splitlines())); seen={put(ms)}
    for turns in varied(ms):
        key=put(turns)
        if key not in seen:
            print(f'{src.stem}-v{len(seen)}',key);seen.add(key)
