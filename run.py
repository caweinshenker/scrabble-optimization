"""Reproduce both solitaire replays, score bounds, and optional schedule sweep."""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse, hashlib, os, subprocess, sys
from verify import audit, read_words, full_words
from recover import check
from encode import blocks
HERE=Path(__file__).resolve().parent
EXPECTED='4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893'
def relevant(grid,lex):
    board={1+i%15+(1+i//15)*1j:c for i,c in enumerate(grid.upper()) if c!='.'}
    return {w[i:j] for _,w in full_words(board) for i in range(len(w)) for j in range(i+2,len(w)+1) if w[i:j] in lex}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('wordfile',type=Path,nargs='?',help='Matching CSW24 transcription, one word per line')
    p.add_argument('--all',action='store_true',help='Also rerun all template searches')
    p.add_argument('--serial',action='store_true',help='Build without OpenMP')
    p.add_argument('--threads',type=int,default=6)
    args=p.parse_args()
    if args.wordfile is None and args.all:p.error('--all needs a CSW24 text file')
    src=args.wordfile.resolve() if args.wordfile else None
    os.chdir(HERE)
    if args.wordfile:
        lex=read_words(src)
        b=('\n'.join(sorted(lex))+'\n').encode('ascii')
        if hashlib.sha256(b).hexdigest()!=EXPECTED:raise ValueError('CSW24 transcription or normalization differs')
    else:print('Offline replays and fixed-grid proofs use the included substring lists only.',flush=True)
    # Keep the earlier grid for the Lean and schedule comparisons.
    examples=[(Path("paper/anc/witness"),4084),(Path("witness"),4083)]
    for base,expected in examples:
        subset=read_words(base.with_name("relevant.txt"))
        vocab=lex if src else subset
        history=base.with_suffix(".moves").read_text().splitlines()
        score,grid,_=audit(history,vocab,expected,False)
        if grid!=''.join(base.with_suffix(".board").read_text().split()):
            raise ValueError(f'Letter grid mismatch at {base}')
        if relevant(grid,vocab)!=subset:
            raise ValueError(f'Inconsistent substring list at {base}')
        print('Verified replay',score,'in',len(history),'turns.',flush=True)
    control=Path("witness.moves").read_text().splitlines()
    with TemporaryDirectory() as td:
        td=Path(td)
        env={**os.environ,'OMP_NUM_THREADS':str(args.threads)}
        def compile(src,parallel=False):
            out=td/Path(src).stem
            cmd=[os.environ.get('CXX','g++'),'-std=c++20','-O3',src,'-o',out]
            if parallel and not args.serial:cmd.append('-fopenmp')
            subprocess.run(cmd,check=True)
            return out
        def run(cmd,**kw):
            return subprocess.run(cmd,env=env,check=True,text=True,**kw)
        if args.wordfile:
            src=td/'words';src.write_bytes(b)
        part=compile('partition.cpp')
        for base,expected in examples:
            fixed=run([part,src or base.with_name("relevant.txt"),base],stdout=subprocess.PIPE).stdout
            if not fixed.strip().endswith(f'CERTIFIED {base} = {expected}'):
                raise ValueError(f'Fixed-grid result mismatch at {base}')
            print('\n'.join(fixed.strip().splitlines()[-3:]),flush=True)
        if not args.wordfile:return
        proof=[sys.executable, "-B", "paper/anc/reproduce.py", src, "--threads", str(args.threads)]
        if args.serial:proof.append("--serial")
        run(proof)
        solver=compile('search.cpp',True)
        one=td/'solo'
        one.write_text('witness '+blocks(control)+'\n')
        def solve(file,target,expected):
            print('Testing',file,'at',target,flush=True)
            out=td/'run.out'
            with open(file)as f, out.open('w')as dest:
                run([solver,src,str(target)],stdin=f,stdout=dest)
            return check(file,out,lex,expected=expected)
        solve(one,4083,4083)
        solve(one,4084,0)
        if args.all:
            for file,target,expected,saved in [('schedules',4057,4083,'lift'),('schedules',4084,0,'full'),('alternate',4084,0,'variations')]:
                results=solve(file,target,expected)
                if results!=check(file,saved,lex,expected=expected):raise ValueError('Schedule sweep differs')
        print('Checks passed.')
if __name__=='__main__':main()
