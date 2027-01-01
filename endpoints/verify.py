"""Recompute the endpoint bound with two integer implementations."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
LEXICON = "4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893"
PRICES = "2aa4f11200d5d8aadb5d84a116049b5b4256c404889dfa14fa85750a88f75caa"
TOTAL = 4876236


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("words", type=Path)
    parser.add_argument("--threads", type=int, default=4, help="use 1 without OpenMP")
    args = parser.parse_args()
    require(args.threads > 0, "Positive thread count required")
    words = sorted(set(args.words.read_text(encoding="utf-8-sig").upper().split()))
    data = ("\n".join(words) + "\n").encode("ascii")
    require(hashlib.sha256(data).hexdigest() == LEXICON, "Dictionary digest mismatch")
    prices = HERE / "books.txt"
    require(hashlib.sha256(prices.read_bytes()).hexdigest() == PRICES, "Price digest mismatch")
    flags = ["-fopenmp"] if args.threads > 1 else []
    expected = f"pairs 34515625 feasible 32160536 adjusted {TOTAL}"
    with tempfile.TemporaryDirectory() as folder:
        base = Path(folder)
        lex = base / "lexicon"
        lex.write_bytes(data)
        for name in ("prefix", "mask"):
            exe = base / name
            subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", "-O3", *flags,
                            HERE / f"{name}.cpp", "-o", exe], check=True)
            result = subprocess.check_output([exe, lex, prices], text=True,
                    env={**os.environ, "OMP_NUM_THREADS": str(args.threads)})
            print(name, result, sep="\n", flush=True)
            require(result.splitlines()[-2:] == [expected, f"Upper bound {TOTAL // 1000}"],
                    f"Unexpected {name} result")
    print("Both endpoint checks agree.")


if __name__ == "__main__":
    main()
