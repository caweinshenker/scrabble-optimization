"""Fit a new dual table to specified opposing edge pairs. Never used as a proof.
The independent integer program checks all tables and every edge pair.
"""
import ctypes as ct
import argparse, hashlib
import sys
import time
from pathlib import Path
import os, tempfile, subprocess
import numpy as np

HERE=Path(__file__).resolve().parent
S=1000
bag=np.array([9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2],np.int64)
face=np.array([1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0])
# Order of representative lines is two outside lines, the centre, then six interior types.
def layout(case):
    if case not in (0,1,2):raise ValueError(case)
    edges=[(8,8,7,8,8,7),(11,8,7,8,8,10),(11,11,7,9,9,10)][case]
    rows=list(edges[:3])+list(range(1,7))
    cols=list(edges[3:])+list(range(1,7))
    return np.array(rows+cols,np.int32)
copies=np.array([1,1,1]+[2]*6,dtype=np.int64).tolist()*2
def kind(pos):
    return 0 if pos in (0,14) else 1 if pos==7 else 2
def initialize(folder):
    global lib
    lib=ct.CDLL(str(Path(folder)/'price.so'))
    if lib.load_data(str(folder).encode()):raise RuntimeError('Incorrect data folder')
    lib.measure.argtypes=[ct.c_int,ct.c_void_p,ct.c_void_p,ct.c_void_p]
    lib.measure.restype=None

def evaluate(types,price):
    assert price.shape==(18,15,27) and (np.abs(price.astype(np.int64))<=10000000).all()
    q=np.ascontiguousarray(price,dtype=np.int32)
    ans=np.zeros((len(types),15,16,17),np.int32)
    lib.measure(len(types),types.ctypes.data,q.ctypes.data,ans.ctypes.data)
    upper=[]
    for records in ans:
        val=[0]*16
        for y in range(1,16):
            val[y]=max(val[y-1],max(val[max(0,x-1)]+int(records[x,y,0]) for x in range(y)))
        upper.append(val[15])
    return ans,upper

def fit(original,scratch,pairs,output,rounds):
    case=2
    import highspy as hs
    types=layout(case)
    # The linear program suggests prices. It is outside the trusted proof.
    # Tile charges on the two axes are half the bag price plus opposite transfers.
    idx=np.empty((18,15,27),int)
    sign=np.array([1]*9+[-1]*9)[:,None,None]
    for t in range(18):
        tt=t%9
        a=0 if tt<2 else 1 if tt==2 else 2
        for i in range(15):
            b=kind(i)
            r=0 if tt<2 else 7 if tt==2 else tt-2
            c=min(i,14-i)
            if t>=9:r,c=c,r
            if case>0 and r==0:
                idx[t,i]=27+27*c+np.arange(27)
            else:
                idx[t,i]=27+27*(8*r+c)+np.arange(27)
    offset=int(idx.max())+1
    N=offset+18*16
    h=hs.Highs()
    h.setOptionValue('output_flag',False)
    h.setOptionValue('threads',1)
    h.setOptionValue('solver','simplex')
    cost=np.zeros(N)
    cost[:27]=2*bag
    cost[offset:]=np.repeat(copies,16)
    lb=np.zeros(N);lb[27:offset]=-500
    ub=np.full(N,2000.);ub[:offset]=500
    h.addVars(N,lb,ub)
    h.changeColsCost(N,np.arange(N),cost)
    solution=np.zeros(N)
    ntables=int(original[0])
    if not 3<=ntables<10:raise ValueError("Need 3 to 9 tables")
    tables=original[1:].reshape(ntables,-1)
    cash=tables[2,1:28]
    orig=tables[2,28:].reshape(18,15,27)
    lb[:27]=np.maximum(-10,-cash/(2*S))
    ub[:27]=10
    lb[27:offset]=-2
    ub[27:offset]=2
    h.changeColsBounds(offset,np.arange(offset),lb[:offset],ub[:offset])
    edges=np.fromfile(scratch/'0.dat',np.uint8).reshape(-1,20)
    grossEdge={''.join(chr(65+a)for a in r[:15]):int(r[18])+256*int(r[19]) for r in edges[edges[:,17]==27]}
    print('using',len(pairs),'pairs')
    best=10**12
    started=time.monotonic()
    for step in range(rounds):
        money=np.rint(solution*S).astype(np.int64)
        p=orig+money[:27]+sign*money[idx]
        ans,parts=evaluate(types,p)
        parts[0]=parts[1]=0
        scores=[]
        for u,v in sorted(pairs):
            gain=grossEdge[u]+grossEdge[v]; cells=[]
            for t,w in enumerate((u,v)):
                for i,ch in enumerate(w):
                    a=ord(ch)-65
                    if p[t,i,a]>p[t,i,26]+27000*face[a]:
                        gain-=27*face[a]
                        a=26
                    cells.append((t,i,a))
            net=gain*S-sum(p[t,i,a] for t,i,a in cells)
            parts[0]=max(parts[0],net)
            scores.append((net,gain,cells))
        total=int(bag@(cash+2*money[:27]))+sum(n*t for n,t in zip(copies,parts))+500*S
        if total<best:
            best=total
            new=cash+money[:27]*2
            if np.any(new<0):raise RuntimeError("Negative tile price")
            with output.open("w") as out:
                print(ntables+1,file=out)
                for row in [*tables,np.r_[5,new,p.ravel()]]:
                    print(*row[:28],file=out)
                    for prices in row[28:].reshape(-1,27):print(*prices,file=out)
        bounds=[];start=[];indices=[];values=[]
        prev=solution[offset:].reshape(18,16)
        for net,gain,cells in scores:
            if net<=prev[0,0]*S+10:continue
            start.append(len(indices))
            bounds.append(gain-sum(orig[t,i,a] for t,i,a in cells)/S)
            indexes={offset:1}
            for t,i,a in cells:
                tr=idx[t,i,a]
                indexes[a]=indexes.get(a,0)+1
                indexes[tr]=indexes.get(tr,0)+1
            indices.extend(indexes.keys());values.extend(indexes.values())
        for t in range(2,18):
            weights=np.cumsum(prev[t])*S
            for x in range(15):
                for y in range(x+1,16):
                    net,gross=ans[t,x,y,:2]
                    loss=net-weights[y]+(weights[x-1] if x else 0)
                    if loss<=0.02*S:continue
                    start.append(len(indices))
                    bounds.append(int(gross)-sum(orig[t,i,ans[t,x,y,2+i]] for i in range(x,y))/S)
                    indexes={}
                    for i in range(x,y):
                        a=ans[t,x,y,2+i]
                        tr=idx[t,i,a]
                        indexes[a]=indexes.get(a,0)+1
                        indexes[tr]=indexes.get(tr,0)+(1 if t<9 else -1)
                    indices.extend(indexes.keys());values.extend(indexes.values())
                    indices.extend(range(offset+t*16+x,offset+t*16+y+1))
                    values.extend([1]*(y+1-x))
        lower=h.getObjectiveValue()+500+bag@cash/S
        print(case,step,'cuts',len(start),'lp',round(lower,3),'pair estimate',total/S,'best',best/S,'sec',round(time.monotonic()-started,2),flush=True)
        if not start or (step>0 and best/S<=lower+0.5):break
        h.addRows(len(start),bounds,[hs.kHighsInf]*len(start),len(indices),start,indices,values)
        h.run()
        if h.getModelStatus()!=hs.HighsModelStatus.kOptimal:raise ValueError(h.getModelStatus())
        trial=np.array(h.getSolution().col_value)
        solution=0.32*solution+0.68*trial if step>4 else trial
    return best


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dictionary",type=Path)
    parser.add_argument("tables",type=Path)
    parser.add_argument("pairs",type=Path,help="Two words per row, optional trace scores afterward")
    parser.add_argument("output",type=Path)
    parser.add_argument("--rounds",type=int,default=80)
    parser.add_argument("--threads",type=int,default=6)
    args=parser.parse_args()
    if args.output.exists():parser.error("Select a new output file")
    if args.rounds<1:parser.error("Need positive rounds")
    pairs={tuple(line.split()[:2])for line in args.pairs.read_text().splitlines()if line.strip()}
    if not pairs or any(len(pair)!=2 for pair in pairs):parser.error("Expected opposing edge pairs")
    words=sorted(set(args.dictionary.read_text(encoding="utf-8-sig").upper().split()))
    raw=("\n".join(words)+"\n").encode("ascii")
    if hashlib.sha256(raw).hexdigest()!="4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893":
        raise ValueError("Use matching CSW24 list")
    os.environ["OMP_NUM_THREADS"]=str(args.threads)
    with tempfile.TemporaryDirectory()as name:
        folder=Path(name)
        (folder/"words").write_bytes(raw)
        cc=[os.getenv('CXX','g++'),'-std=c++20','-O3','-fopenmp']
        subprocess.run(cc+[HERE/'prepare.cpp','-o',folder/'prepare'],check=True)
        subprocess.run(cc+['-shared','-fPIC',HERE/'price.cpp','-o',folder/'price.so'],check=True)
        subprocess.run([folder/'prepare',folder/'words',folder,'50','5'],check=True)
        initialize(folder)
        fit(np.fromstring(args.tables.read_text(),sep=" ",dtype=np.int64),folder,pairs,args.output,args.rounds)
        print("Table written. Run the integer checker on the new table file to obtain a global result.")
