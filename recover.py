"""Convert coordinate-only schedules + search result grids to verified replays."""
import sys, re
from pathlib import Path
from verify import audit,read_words
def parse(seq):
    return [tuple(15*(ord(t[i])-65)+ord(t[i+1])-65 for i in range(0,len(t),3))for t in seq.split()]
def recover(seq,grid):
    if len(grid)!=225:raise ValueError("Grid length")
    occ=set();hist=[]
    for m in parse(seq):
        occ.update(m)
        p=min(m);r,c=divmod(p,15)
        d=1 if all(q//15==r for q in m) else 15
        if len(m)==1 and not ((c and p-1 in occ)or(c<14 and p+1 in occ)):d=15
        while p-d in occ and (d==15 or p%15):p-=d
        x,y=divmod(p,15)
        label=str(x+1)+chr(65+y) if d==1 else chr(65+y)+str(x+1)
        w=''
        while p in occ:
            w+=grid[p]
            if d==1 and p%15==14:break
            p+=d
        hist.append(label+' '+w)
    return hist

def check(schedules,output,vocabulary,dest=None,expected=None):
    rows=dict(l.split(maxsplit=1) for l in Path(schedules).read_text().splitlines())
    results={};pending=0
    if dest:Path(dest).mkdir(exist_ok=True,parents=True)
    for line in Path(output).read_text().splitlines()[1:]:
        name,slots,domains,status,best,*counts,grid=line.split()
        if name in results or name not in rows:raise ValueError("Unknown or repeated schedule")
        if status not in ("DONE","OPEN"):raise ValueError(status)
        pending+=int(status=="OPEN")
        results[name]=int(best)
        if grid!='-':
            hist=recover(rows[name],grid)
            sc,g,_=audit(hist,vocabulary,int(best),False)
            if grid!=g or grid.count('.')!=125:raise ValueError("Board mismatch")
            if dest:
                if not re.fullmatch(r'[a-zA-Z0-9_-][a-zA-Z0-9_.-]*',name):
                    raise ValueError('Unsafe output identifier')
                base=Path(dest)/(str(sc)+'-'+name)
                with Path(str(base)+'.moves').open('x',encoding='ascii') as out:
                    out.write('\n'.join(hist)+'\n')
                with Path(str(base)+'.board').open('x',encoding='ascii') as out:
                    out.write(''.join(grid[i:i+15]+'\n' for i in range(0,225,15)))
            print(name,sc,len(hist),'turns')
        elif int(best)!=0:raise ValueError("Missing winning grid")
    if set(results)!=set(rows):raise ValueError("Incomplete scan")
    best=max(results.values())
    print(len(results),'cases,',pending,'unfinished. Best returned score',best or 'below cutoff')
    if expected is not None and (pending or best!=expected):raise ValueError("Unexpected result")
    return results
if __name__=='__main__':
    check(sys.argv[1],sys.argv[2],read_words(sys.argv[3]),sys.argv[4]if len(sys.argv)>4 else None)
