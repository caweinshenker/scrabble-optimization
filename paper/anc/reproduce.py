"""Authenticate the input, check the witness and recompute the three upper bounds."""
import argparse
from collections import Counter
from functools import lru_cache
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True
from verify import audit, read_words, BAG

HERE = Path(__file__).resolve().parent
WORDS = "4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893"
PRICES = "813d01f31ff4deaabd05776a9773471670034ee43877312af8c069aa5a48fe8e"


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def count_edges(lex):
    """The two six-letter arms can be tested separately, without any prices."""
    @lru_cache(None)
    def cost(block):
        # The surviving prefix is either the full block, or ends just
        # before the first new tile. Blank assignments are relaxed.
        if len(block) < 2 or block in lex:
            return 0
        return 1 + min(cost(block[j+1:]) for j in range(len(block))
                       if j < 2 or block[:j] in lex)

    freq = Counter()
    over = 0
    for w in lex:
        if len(w) != 15:
            continue
        if sum((Counter(w) - BAG).values()) > 2:
            over += 1
            continue
        freq[cost(w[1:7]) + cost(w[8:14])] += 1
    histogram = [freq[i] for i in range(13)]
    require(over == 4 and histogram == [4,142,1849,2764,1116,74,3] + [0]*6,
            "15-letter split histogram mismatch")
    print("Factor-27 spellings:",sum(histogram[:5]),"of",sum(histogram)+over,
          "| extras",histogram[:7],flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dictionary",type=Path)
    parser.add_argument("--threads",type=int,default=4)
    parser.add_argument("--serial",action="store_true")
    args = parser.parse_args()
    if args.threads < 1:
        parser.error("Positive thread count required")
    lex = read_words(args.dictionary)
    norm = ("\n".join(sorted(lex)) + "\n").encode("ascii")
    require(hashlib.sha256(norm).hexdigest() == WORDS, "Dictionary digest mismatch")
    prices = HERE/"prices.txt"
    require(hashlib.sha256(prices.read_bytes()).hexdigest() == PRICES, "Price digest mismatch")
    moves = (HERE/"witness.moves").read_text().splitlines()
    score, grid, seen = audit(moves, lex, 4084, False)
    require(grid == "".join((HERE/"witness.board").read_text().split()), "Witness grid mismatch")
    require(len(moves)==35 and grid.count(".")==125 and len(seen)==52,"Witness mismatch")
    print("Legal lower certificate:", score, "in", len(moves), "moves",flush=True)
    count_edges(lex)
    env = dict(os.environ,OMP_NUM_THREADS=str(args.threads))
    with TemporaryDirectory() as d:
        src = Path(d)/"words"
        src.write_bytes(norm)
        logs = []
        for name in ("check","check30"):
            exe = Path(d)/name
            cc = [os.environ.get("CXX","g++"),"-std=c++20","-O3"]
            if not args.serial:
                cc.append("-fopenmp")
            subprocess.run(cc+[HERE/(name+".cpp"),"-o",exe],check=True)
            line = subprocess.check_output([exe,src,prices],text=True,env=env)
            print(line,end="",flush=True)
            logs.append(line)
    direct, alt = logs
    require(direct == (HERE/"expected.txt").read_text(), "Published result differs")
    rows = [[int(i) for i in z.split()] for z in re.findall(r"case \d \| lines (.*)",direct)]
    cross = [[int(i) for i in (r+" "+c).split()]
             for r,c in re.findall(r"Case \d \| rows (.*?) \| columns (.*)",alt)]
    require(rows==cross and len(rows)==3 and all(len(r)==30 for r in rows),
            "The two programs disagree on line maxima")
    budgets = re.findall(r"bag (\d+) \| line sum (\d+) \| reserve 500000 \| total (\d+) /", direct)
    other = re.findall(r"bag (\d+) \| lines (\d+) \| reserve 500000 \| (\d+)/",alt)
    require(budgets==other and len(budgets)==3, "Budget mismatch")
    for row,(budget,total,upper) in zip(rows,budgets):
        require(sum(row)==int(total) and int(upper)==int(total)+int(budget)+500000,
                "Arithmetic mismatch")
    upper = max(int(b[2]) for b in budgets)//1000
    require(direct.endswith(f"integer upper bound {upper}\n")
            and alt.endswith(f"Global upper bound {upper}\n"),"Floor mismatch")
    require("Eligible x27 spellings: 5875\n" in alt,"Edge count mismatch")
    print(f"Verified interval before conditioning on endpoints [{score}, {upper}]. Both checks agree on all 90 lines.")


if __name__ == "__main__":
    main()
