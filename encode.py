"""Reduce replays to sequences of fresh cells. Never pass a spelling to the optimizer."""
import re,sys,csv
from pathlib import Path
from string import ascii_uppercase as ABC
def blocks(moves):
    old=set();result=[]
    for m in moves:
        label,w=m.split()
        r=int(re.search(r'\d+',label)[0])-1;c=ABC.index(re.search('[A-O]',label)[0])
        added=''
        for j in range(len(w)):
            a,b=(r+j,c) if label[0].isalpha() else (r,c+j)
            if not (0<=a<15 and 0<=b<15):raise ValueError(m)
            if (a,b) in old:continue
            added+=ABC[a]+ABC[b]+'.';old.add((a,b))
        if not 3<=len(added)<=21:raise ValueError(m)
        result.append(added)
    if len(old)!=100:raise ValueError("Expected exactly 100 occupied cells")
    return ' '.join(result)
if __name__=='__main__':
    for name in sys.argv[1:]:
        p=Path(name)
        if p.suffix=='.tsv':
            with p.open()as f:
                rows=csv.reader(f,delimiter='\t');next(rows)
                for i,row in enumerate(rows,1):print(p.stem+'-'+str(i),blocks(row[-1].split('|')))
        else:print(p.stem,blocks(p.read_text().splitlines()))
