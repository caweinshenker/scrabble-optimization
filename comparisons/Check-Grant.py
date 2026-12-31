"""Check Jeff Grant's 2009 solitaire Scrabble game, Word Ways 42(4), pp. 259–260.

Use Python 3.10+ without optimization (-O disables assertions).
    python3 Check-Grant.py
    python3 Check-Grant.py /path/to/CSW24.txt

The first command checks the physical replay and scores. The second checks
vocabulary, proves a ceiling over all ways to reletter the same 28 turns, and checks
a lower bound on the number of letter changes required on the same 100 squares.
The optional input is the 280,887-word transcription used in this project.
https://digitalcommons.butler.edu/wordways/vol42/iss4/11/
https://github.com/Josephacoyne/wordmaster_-csw24-trainer
"""
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
from string import ascii_uppercase as ABC
import sys, re

if not __debug__:
    raise RuntimeError("Run without -O so all checks execute.")

# Reconstructed from the printed scores, plays and grid, with I at G13.
# Start square, direction, full main word (lowercase blank), printed score.
TURNS = """E8 H PUDDING 74
A9 H ELAEINE 69
C8 V CARGOMEN 76
A8 H JACKPUDDINGHOOD 504
B7 V GALVANIzE 116
D4 V BREAKENET 126
D4 H BRI 5
B10 H VRNS 12
E1 V ULTRApAPIST 115
D4 H BRIE 6
G3 H WU 18
D4 H BRIEF 23
E1 H UE 2
B2 H SOULWARD 115
B1 H RE 6
E1 H UEN 10
G3 H WUO 11
I1 H AT 6
I1 H ATI 3
B14 H zEOLITISE 62
E15 H OX 20
E15 H OXY 18
I15 H AM 10
I15 H AMP 7
A7 V IJE 13
G13 V ITY 6
A1 H FREQUENTATIVELY 1361
A15 H BENZOXYCAMPHORS 1676"""
PREMIUM = [
    "T..d...T...d..T",
    ".D...t...t...D.",
    "..D...d.d...D..",
    "d..D...d...D..d",
    "....D.....D....",
    ".t...t...t...t.",
    "..d...d.d...d..",
    "T..d...D...d..T",
]
PREMIUM += PREMIUM[-2::-1]
# T and D multiply words. t and d multiply letters.
BAG = dict(zip(ABC + "?", [9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2]))
VALUE = dict(zip(ABC, [1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10]))
DIGEST = "4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893"
# Each cell has a unique integer label, with a border between rows.
CELLS = {17*r+c: v for r,row in enumerate(PREMIUM,1) for c,v in enumerate(row,1)}

def load(path):
    words = set(Path(path).read_text(encoding="utf-8-sig").upper().split())
    normalized = ("\n".join(sorted(words)) + "\n").encode("ascii")
    if sha256(normalized).hexdigest() != DIGEST:
        raise ValueError("The input differs from the CSW24 transcription used in this audit.")
    return words

def runs(board):
    for p in sorted(board):
        for d in (1,17):
            if p-d in board or p+d not in board:
                continue
            seq = [p]
            while seq[-1]+d in board:
                seq.append(seq[-1]+d)
            yield tuple(seq)

def replay(words):
    board, used, weight = {}, Counter(), Counter()
    terms, missing, final = [], [], []
    total = printed = bonus = 0
    for turn, row in enumerate(TURNS.splitlines(),1):
        start, axis, main, original = row.split()
        p = ABC.index(start[0])+1 + 17*int(start[1:])
        d = {"H":1,"V":17}[axis]
        line = tuple(p+i*d for i in range(len(main)))
        assert p-d not in board and p+len(main)*d not in board
        fresh = set(line) - board.keys()
        assert 1 <= len(fresh) <= 7
        if turn == 1:
            assert len(fresh) >= 2 and 17*8+8 in fresh
        else:
            assert any(q+j in board for q in fresh for j in (-17,-1,1,17))
        for q,a in zip(line,main):
            assert q in CELLS and a.upper() in VALUE
            if q in fresh:
                k = a if a.isupper() else "?"
                used[k] += 1
                assert used[k] <= BAG[k]
                board[q] = a
            else:
                assert board[q] == a
        new = [s for s in runs(board) if not fresh.isdisjoint(s)]
        assert line in new
        bingo = 50 if len(fresh) == 7 else 0
        points = bingo
        bonus += bingo
        names = []
        for s in new:
            m = 1
            for q in s:
                if q in fresh:
                    m *= {"T":3,"D":2}.get(CELLS[q],1)
            for q in s:
                k = m * ({"t":3,"d":2}.get(CELLS[q],1) if q in fresh else 1)
                weight[q] += k
                points += k * VALUE.get(board[q],0)
            name = "".join(board[q] for q in s).upper()
            bad = words is not None and name not in words
            if bad:
                missing.append((turn,name))
            names.append(name+("!" if bad else ""))
            terms.append(s)
        assert points == int(original) + (turn==26), (turn,points,original)
        total += points
        printed += int(original)
        print(f"{turn:2d} {start:>3} {axis} {points:4d} {total:4d}   {' '.join(names)}")
    assert used == BAG and len(board)==100 and len(terms)==68
    assert (bonus,printed,total)==(550,4470,4471)
    assert total == bonus+sum(weight[p]*VALUE.get(a,0) for p,a in board.items())
    print(f"Printed {printed}, replay {total}. Only turn 26 differs. Both blanks score zero.")
    if words is not None:
        final = ["".join(board[q] for q in s).upper() for s in runs(board)]
        assert (len(final),len(set(final)-words)) == (37,27)
        assert len(set(w for i,w in missing)) == 39 and len(set(i for i,w in missing))==24
        assert missing[0]==(2,"ELAEINE")
        print("! marks words absent from the supplied list. 39 of 68 fail, across 24 turns.")
        print("27 of the 37 words still visible at the end are absent.")
        rows = ["".join(board.get(17*r+c,".").upper() for c in range(1,16)) for r in range(1,16)]
        change_bound(rows, words)
    return weight, terms, bonus

def change_bound(board,lexicon):
    """Compare disjoint groups of rows, dropping some cross checks to get a lower bound.
    A row pair must respect two-letter vertical runs and part of a three-letter run.
    Only pairs strictly closer than the best found so far need to be tested.
    """
    words = defaultdict(list)
    for w in lexicon:
        words[len(w)].append(w)
    two = set(words[2])
    prefix = {w[:2] for w in words[3]}
    suffix = {w[1:] for w in words[3]}
    bag = Counter(BAG)

    def mismatch(a,b):
        return sum(i != j for i,j in zip(a,b))

    def pairs(i,j,start,cross_columns,partial,side):
        a,b = board[i-1], board[j-1].strip('.')
        assert len(a)==15 and board[j-1].index(b)==start
        # i is the longer row. Each column in cross_columns has a two-letter vertical.
        # The two letters in column partial lie in a three-letter vertical.
        rows1 = sorted((mismatch(a,w),w) for w in words[15])
        rows2 = sorted((mismatch(b,w),w) for w in words[len(b)])
        best = 100
        for d1,w in rows1:
            if d1 + rows2[0][0] >= best:break
            for d2,v in rows2:
                if d1 + d2 >= best: break
                def cross(x):
                    return (w[x]+v[x-start])[::1 if i<j else -1]
                if cross(partial) not in side or any(cross(x) not in two for x in cross_columns): continue
                if sum((Counter(w+v)-bag).values())>2:continue
                best = d1+d2
        print('rows',i,j,best)
        return best

    a = pairs(1,2,1,[1,2,3,5],8,prefix)
    b = pairs(8,9,0,[5,6],0,suffix)
    c = pairs(15,14,1,[3,4,5,7,8,9],6,suffix)
    remaining = [w for i,row in enumerate(board,1) if i not in (1,2,8,9,14,15) for w in re.findall('[A-Z]{2,}',row)]
    d = sum(min(mismatch(w,v) for v in words[len(w)]) for w in remaining)
    print('Other rows',d)
    assert (a,b,c,d)==(10,11,14,7)
    print('Lower bound on changed letters',a+b+c+d)

def ceiling(words,weight,terms,bonus):
    # Compute the bound in eighths of a point. VALUE is in whole points.
    # Each physical tile contributes its price plus its excess over price.
    # Give a blank price zero. Replacing a negative excess by zero is safe.
    price = dict(zip(ABC,[16,648,235,64,16,176,64,599,16,456,240,16,347,
                         96,16,408,632,16,16,16,16,176,176,518,556,2104]))
    def excess(p,a):
        return max(0,8*weight[p]*VALUE[a]-price[a])
    budget = sum(BAG[a]*price[a] for a in ABC)
    ceiling8 = 8*bonus + budget
    free = set(weight)
    longs = sorted(s for s in terms if len(s)==15)
    assert len(longs)==3
    for line in longs:
        assert free.issuperset(line)
        free.difference_update(line)
        # Each earlier scored substring in this line must be a listed word.
        slices = []
        for s in terms:
            if len(s)<15 and set(s)<=set(line):
                j = line.index(s[0])
                assert line[j:j+len(s)]==s
                slices.append(slice(j,j+len(s)))
        choices = [w for w in words if len(w)==15 and all(w[t] in words for t in slices)]
        best = max(sum(excess(p,a) for p,a in zip(line,w)) for w in choices)
        ceiling8 += best
        print(f"Row {line[0]//17:2d}   {len(choices)} spellings   maximum excess {best}/8")
    # Even allowing free choice of every other letter cannot beat this bound.
    other = sum(max(excess(p,a) for a in ABC) for p in free)
    ceiling8 += other
    print(f"Tile price budget {budget}/8, other squares {other}/8, bonuses {bonus}.")
    assert ceiling8 == 31124
    print(f"At most {ceiling8}/8 points. Integer ceiling {ceiling8//8} for these placements only.")

if __name__=="__main__":
    words = load(sys.argv[1]) if len(sys.argv)>1 else None
    data = replay(words)
    if words is not None:
        ceiling(words,*data)
    else:
        print("Pass the matching CSW24 word file to test vocabulary and the 28-turn ceiling.")
