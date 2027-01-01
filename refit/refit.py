"""Refit the two-edge case of a prior 4,935 certificate.

Run refit.py REPO WORDS OUTPUT with a checkout containing pricing/prepare.cpp,
pricing/common.hpp and paper/anc/prices.txt. The fitting algorithm only
suggests prices. Independently verify the resulting integer certificate.
"""
import argparse
import ctypes as ct
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["OMP_NUM_THREADS"] = "1"
import highspy as hs
import numpy as np

HERE = Path(__file__).resolve().parent
STOCK = np.array([9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2])
OFFSET = 27 + 15*15*27
SLOTS = np.arange(27, OFFSET).reshape(15,15,27)
SLOTS = np.concatenate([SLOTS, SLOTS.transpose(1,0,2)])
OLD = "696a49d1fadeb86361652a6080216e5ab016890138d07597476af2c7842b2dd6"
LEX = "4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893"


def prices(x):
    # At each crossing, the two directional prices sum to the bag price.
    rows = x[27:OFFSET].reshape(15,15,27)
    cols = x[:27] - rows.transpose(1,0,2)
    return np.ascontiguousarray(np.concatenate([rows, cols]), dtype=float)


def save(path, base, x):
    grid = prices(x).astype(int)
    with path.open("w") as stream:
        print(3, file=stream)
        for row in [*base[:2], np.r_[5, x[:27].astype(int), grid.ravel()]]:
            print(*row[:28], file=stream)
            for square in row[28:].reshape(-1,27):
                print(*square, file=stream)


def weights(values):
    # Incremental prefix maxima are feasible boundary allocations.
    dp = np.zeros((30,16))
    for y in range(1,16):
        before = np.column_stack([dp[:,0], dp[:,:y-1]])
        dp[:,y] = np.maximum(dp[:,y-1], (before + values[:,:y,y]).max(axis=1))
    return np.column_stack([dp[:,0], np.diff(dp, axis=1)])


def fit(lib, temp, seed, radius, tolerance, trim):
    values = np.empty((30,15,16))
    pool = np.empty((600000,19), dtype=np.int32)
    count = OFFSET + 30*16
    ref = np.rint(seed)
    p = prices(ref)
    loaded = lib.load(os.fsencode(temp), p.ctypes.data, radius+2, values.ctypes.data)
    if loaded <= 0:
        raise ValueError("Failed to load terminal histories")
    result = ref
    best = 500000 + STOCK @ ref[:27] + weights(values).sum()
    print(f"Radius {radius}, {loaded} records, initial bound {best}", flush=True)

    def query(x, w=None, tol=-0.0001):
        price = prices(x)
        limit = np.zeros_like(values)
        if w is not None:
            d = w.cumsum(axis=1)
            prior = np.column_stack([d[:,0]*0, d[:,:14]])
            limit = np.ascontiguousarray(d[:,None,:] - prior[:,:,None])
        n = lib.query(price.ctypes.data, limit.ctypes.data, tol,
                      values.ctypes.data, len(pool), pool.ctypes.data)
        if not 0 <= n <= len(pool):
            raise ValueError("Too many separation cuts")
        return pool[:n]

    model = hs.Highs()
    for option, value in [("threads",1), ("output_flag",False), ("solver","ipm"),
                          ("run_crossover","off"), ("ipm_optimality_tolerance",1e-7)]:
        model.setOptionValue(option, value)
    lb = np.r_[np.maximum(ref[:27]-radius, 0), ref[27:]-radius, np.zeros(480)]
    ub = np.r_[ref+radius, np.full(480, 2000000)]
    model.addVars(count, lb, ub)
    objective = np.r_[STOCK, np.zeros(OFFSET-27), np.ones(480)]
    model.changeColsCost(count, np.arange(count), objective)
    known = {}

    def cuts(records):
        # The boundary weights x through y must cover the priced word
        # occupying [x,y). A separating vacancy keeps boundary sets disjoint.
        starts, indices, coefficients, rhs = [], [], [], []
        for rec in records:
            key = rec.tobytes()
            if key in known:
                continue
            t, x, y, gross = map(int,rec[:4])
            known[key] = gross
            starts.append(len(indices))
            rhs.append(gross)
            row = {}
            for j in range(x,y):
                letter = int(rec[4+j])
                slot = SLOTS[t,j,letter]
                if t < 15:
                    row[slot] = 1
                else:
                    row[slot] = -1
                    row[letter] = row.get(letter,0)+1
            indices.extend(row.keys())
            coefficients.extend(row.values())
            indices.extend(range(OFFSET+16*t+x,OFFSET+16*t+y+1))
            coefficients.extend([1]*(y+1-x))
        if starts:
            model.addRows(len(starts),rhs,[hs.kHighsInf]*len(starts),len(indices),
                          starts,indices,coefficients)
        return len(starts)

    cuts(query(ref,weights(values),tolerance))
    for iteration in range(14 if trim else 100):
        model.run()
        if model.getModelStatus() != hs.HighsModelStatus.kOptimal:
            raise RuntimeError(model.getModelStatus())
        state = model.getSolution()
        x = np.array(state.col_value)
        lp = 500000 + model.getObjectiveValue()
        if trim and iteration in (1,2,4,6):
            slack = np.array(state.row_value) - np.array(list(known.values()))
            idle = (slack > max(100,radius/3)) & (np.abs(state.row_dual) < 5e-6)
            prune = np.flatnonzero(idle).astype(np.int32)
            if len(prune):
                model.deleteRows(len(prune),prune)
                keys = list(known)
                for ix in prune:
                    del known[keys[ix]]
        w = x[OFFSET:].reshape(30,16)
        new = query(x,w,0.2)
        if trim and len(new)>4800:
            added = cuts(query(x,w))
            new = query(x,w,0.2)
            added += cuts(new[::(len(new)+1799)//1800])
        else:
            added = cuts(new)
        actual = 500000 + STOCK @ x[:27] + weights(values).sum()
        integer = np.rint(x[:OFFSET])
        query(integer)
        valid = 500000 + STOCK @ integer[:27] + weights(values).sum()
        if valid < best:
            best, result = valid, integer
        print(iteration, "cuts", added, "LP", round(lp,3), "integer", valid,
              "best", best, flush=True)
        if not added or actual < lp+50:
            break
    return result


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("repo", type=Path)
    cli.add_argument("words", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--passes", choices=(1,2,3), type=int, default=3)
    cli.add_argument("--narrow", action="store_true", help="use the smaller third-pass box")
    args = cli.parse_args()
    archive = args.repo / "paper/anc/prices.txt"
    pricing = args.repo / "pricing"
    if hashlib.sha256(archive.read_bytes()).hexdigest() != OLD:
        cli.error("Expected the original 4,935 price file")
    pinned = {
        pricing/"prepare.cpp": "f4c23b2b26ecb4cb4ba467ec2d677847d5cb4c2fc71d1ac429c750f4c928df7b",
        pricing/"common.hpp": "b0306ba639ab8cd151b32ad1ec263c3273ba2a04af36b6ea3c4797161ed8fd55",
        HERE/"start.delta": "4960d3ca20385f9222e36853a6316ceca5c2e4a549d0c8d61d3992d42977a6b5",
    }
    for path, digest in pinned.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            cli.error(f"Unexpected input file {path.name}")
    words = sorted(set(args.words.read_text(encoding="utf-8-sig").upper().split()))
    data = ("\n".join(words)+"\n").encode("ascii")
    if hashlib.sha256(data).hexdigest() != LEX:
        cli.error("Expected the pinned CSW24 list")
    base = np.fromfile(archive,dtype=np.int64,sep=" ")[1:].reshape(3,-1)
    seed = base[2,1:1+OFFSET] + np.loadtxt(HERE / "start.delta",dtype=int).ravel()
    args.output.mkdir(parents=True,exist_ok=False)
    with tempfile.TemporaryDirectory() as tmp:
        temp = Path(tmp)
        source = temp / "words"
        source.write_bytes(data)
        cc = [os.environ.get("CXX","g++"), "-std=c++20", "-O3"]
        subprocess.run([*cc, pricing/"prepare.cpp", "-o", temp/"prepare"],check=True)
        subprocess.run([*cc, "-shared", "-fPIC", "-I", pricing,
                        HERE/"oracle.cpp", "-o", temp/"oracle.so"],check=True)
        subprocess.run([temp/"prepare", source, temp, "50", "5"],check=True)
        lib = ct.CDLL(str(temp/"oracle.so"))
        ptr = ct.c_void_p
        lib.load.argtypes = [ct.c_char_p,ptr,ct.c_double,ptr]
        lib.query.argtypes = [ptr,ptr,ct.c_double,ptr,ct.c_int,ptr]
        final = (900,140,False) if args.narrow else (4900,600,True)
        settings = [(1100,50,False),(2450,700,False),final]
        for i, params in enumerate(settings[:args.passes],1):
            seed = fit(lib, temp, seed, *params)
            save(args.output/f"pass{i}.prices", base, seed)


if __name__ == "__main__":
    main()
