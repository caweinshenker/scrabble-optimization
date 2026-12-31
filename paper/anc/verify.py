"""Score and check a move history independently of both C++ search engines.
Letters before numbers mean down. Lowercase letters on the grid are blanks.
"""
import argparse
import re
from collections import Counter
from pathlib import Path

BAG = Counter(dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ?", (
    9, 2, 2, 4, 12, 2, 3, 2, 9, 1, 1, 4, 2, 6, 8, 2, 1, 6, 4, 6, 4, 2, 2, 1, 2, 1, 2
))))
POINTS = {ch: value for value, group in (
    (1, "AEILNORSTU"), (2, "DG"), (3, "BCMP"), (4, "FHVWY"),
    (5, "K"), (8, "JX"), (10, "QZ")
) for ch in group}


def square(s):
    """Encode a cell as column + row * 1j, both one-indexed."""
    return (ord(s[0]) - 64) + int(s[1:]) * 1j


def cells(text):
    return set(map(square, text.split()))


TW = cells("A1 H1 O1 A8 O8 A15 H15 O15")
DW = cells("B2 C3 D4 E5 K5 L4 M3 N2 H8 B14 C13 D12 E11 K11 L12 M13 N14")
TL = cells("B6 B10 F2 F6 F10 F14 J2 J6 J10 J14 N6 N10")
DL = cells("A4 A12 D1 D8 D15 H4 H12 L1 L8 L15 O4 O12 C7 C9 G3 G7 G9 G13 I3 I7 I9 I13 M7 M9")


def require(ok, description):
    if not ok:
        raise ValueError(description)


def full_words(board):
    """Find each maximal horizontal or vertical run at least two letters long."""
    for p in board:
        for step in (1, 1j):
            if p - step in board or p + step not in board:
                continue
            q, line = p, []
            while q in board:
                line.append(q)
                q += step
            yield line, "".join(board[z] for z in line)


def value(line, board, fresh):
    subtotal, multiplier = 0, 1
    for p in line:
        v = POINTS.get(board[p], 0)  # Lowercase blanks have no face value.
        if p in fresh:
            v *= 3 if p in TL else 2 if p in DL else 1
            multiplier *= 3 if p in TW else 2 if p in DW else 1
        subtotal += v
    return subtotal * multiplier


def audit(moves,lexicon,expected=None,verbose=True):
    board, used, draw = {}, Counter(), []
    word_points = bonuses = count = 0
    spellings = set()
    for i, move in enumerate(moves, 1):
        pos, spelling = move.split()
        tag = f"Turn {i} ({move})"
        require(re.fullmatch(r'(?:[A-O](?:[1-9]|1[0-5])|(?:[1-9]|1[0-5])[A-O])',pos) and
                re.fullmatch('[a-zA-Z]{2,15}',spelling),tag+" has invalid notation")
        if pos[0].isalpha():
            start, step = square(pos), 1j
        else:
            start, step = square(pos[-1] + pos[:-1]), 1
        require(start-step not in board and start+len(spelling)*step not in board,
                tag + " omits part of the word")
        fresh = set()
        for j, ch in enumerate(spelling):
            p = start + j*step
            require(1 <= p.real <= 15 and 1 <= p.imag <= 15, tag + " is off the board")
            require(ch.upper() in POINTS, tag + " has an invalid letter")
            if p in board:
                require(board[p] == ch, tag + " conflicts with an existing tile")
                continue
            tile = ch if ch.isupper() else "?"
            used[tile] += 1
            require(used[tile] <= BAG[tile], tag + " uses too many " + tile + " tiles")
            draw.append(tile)
            board[p] = ch
            fresh.add(p)
        require(1 <= len(fresh) <= 7, tag + " has an invalid tile count")
        require(i > 1 or (square("H8") in fresh and len(fresh) >= 2), "Invalid opener")

        # Every tile must be reachable via edge neighbors from the center.
        seen, todo = set(), [square("H8")]
        while todo:
            p = todo.pop()
            if p in board and p not in seen:
                seen.add(p)
                todo.extend(p+d for d in (1, -1, 1j, -1j))
        require(len(seen) == len(board), tag + " is disconnected")

        terms = []
        for line, term in full_words(board):
            if lexicon is not None:
                require(term.upper() in lexicon, tag + " makes an unlisted word " + term.upper())
            if fresh.isdisjoint(line):
                continue
            terms.append((term, value(line, board, fresh)))
            spellings.add(term.upper())
        require(any(w == spelling for w, _ in terms), tag + " is not a full new word")
        count += len(terms)
        turn_score = sum(n for w, n in terms)
        bonus = 50 if len(fresh) == 7 else 0
        word_points += turn_score
        bonuses += bonus
        detail = " + ".join(f"{w} {n}" for w, n in terms)
        if bonus:
            detail += " + bonus 50"
        if verbose: print(f"{i:2} {pos:>3}   {detail}   (+{turn_score+bonus})   {word_points+bonuses}")

    require(bool(board),"Empty replay")
    penalty=sum(POINTS.get(a,0)*n for a,n in (BAG-used).items())
    score=word_points+bonuses-penalty
    if verbose:
        print("Draw order (? is a blank):", "".join(draw))
        print("Distinct words:", " ".join(sorted(spellings)))
        print(f"{count} word scores, {len(spellings)} distinct spellings, {len(board)} tiles")
        print(f"{word_points} word points + {bonuses} bonuses - {penalty} unused = {score}")
        print(f"All words accepted by the supplied list of {len(lexicon):,} entries.")
    if expected is not None:
        require(score==expected,f"Claimed {expected}, replay gave {score}")
    grid="".join(board.get(c+r*1j,'.') for r in range(1,16) for c in range(1,16))
    return score,grid,spellings

def read_words(filename):
    vocab=set(Path(filename).read_text(encoding='utf-8-sig').upper().split())
    require(all(re.fullmatch('[A-Z]{2,15}',s) for s in vocab),"Expected 2–15 letter words, without definitions.")
    return vocab

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("moves",type=Path)
    p.add_argument("dictionary",type=Path)
    p.add_argument("--expect",type=int)
    args=p.parse_args()
    audit(args.moves.read_text().splitlines(),read_words(args.dictionary),args.expect)
