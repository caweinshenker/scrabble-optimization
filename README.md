# Bounds for solitaire Scrabble

**The best verified game here scores 4,083. Every game under the specified rules scores at most 4,876.** The exact maximum is open. We use free tile selection, the standard English bag and a fixed CSW24 word list.

| Result | Evidence |
|---|---|
| 4,083 is attainable | [34-turn replay](audit.txt) checked by Lean |
| At most 4,898 | [Preprint](Scrabble-Preprint.pdf) and [compiler-backed Lean proof](Scrabble-Lean-Addendum.pdf) |
| At most 4,876 | [Additional edge-pair proof](endpoints/README.md) checked by two integer programs, outside Lean |

[Read the preprint](Scrabble-Preprint.pdf) · [One-page explainer](explainer.pdf) · [Lean addendum](Scrabble-Lean-Addendum.pdf)

## How the tighter bound works

When two plays each use three fresh triple-word squares, their words determine the first and last letters of every line crossing them. The [additional calculation](endpoints/README.md) enforces these letters, checks the pair against the bag and takes the best valid estimate for each of 34,515,625 ordered spelling pairs. It does not prescribe the edge words or the interior geometry.

```sh
python3 endpoints/verify.py /path/to/CSW24.txt --threads 4
```

## The proof in Lean and the preprint

Each legal game has zero, one or two words that collect three fresh triple-word premiums at once. Two such words must lie on opposite edges. A recurrence bounds the scoring history of each word. The proof then assigns separate prices to the row and column use of a tile at each of the 225 squares. Together those two prices cannot exceed that tile’s price in the bag. This covers every legal layout and move order.

| Words collecting three triple-word premiums | Exact upper estimate | Integer upper bound |
|---|---:|---:|
| None | 3,944.884 | 3,944 |
| One | 4,691.013 | 4,691 |
| Two | 4,898.169 | 4,898 |

Since game scores are integers, we round each estimate down. The largest of the three bounds is 37 points below the [previous bound of 4,935](https://github.com/caweinshenker/scrabble-optimization/commit/ab94ff90a03cefffdcbfec839921d6c77a03d219). We changed only the prices in the two-play case. The rules, dictionary, and set of legal boards are unchanged. Two C++ programs agree on all 90 line maxima across the three cases. They use integer arithmetic and need no optimization software.

The [optional price search](refit/README.md) documents the optimization that produced the 4,898 certificate. Only the resulting integers are needed to check the proof.

## Lean verification

[Lean 4.19 source and certificate data](Scrabble-Lean-Certified.zip) · [Theorem and verification log](Scrabble-Lean-Certification.txt)

Lean accepted `Solitaire.LocalCSW24.certified_interval` for the specified 280,887-word list. The kernel checks the 4,083-point replay and the general proof. The upper bound uses `native_decide` for 11 numerical checks, so it also trusts the Lean compiler and runtime through `Lean.ofReduceBool`. Identifying the dictionary file with an official edition remains external.

Extract the archive, enter `Scrabble-Lean` and run the following command with Lean 4.19, Python 3 and a C++20 compiler. The driver regenerates the large temporary tables locally.

```sh
python3 certify.py /path/to/CSW24.txt --jobs 6
```

## Verify the preprint with C++

Use Python 3.10+ and a C++20 compiler. The default compiler is g++. Set `CXX` to change it. Supply the [specific CSW24 transcription](https://github.com/Josephacoyne/wordmaster_-csw24-trainer/blob/a0c6d0527bea0971e07ad724e4e001c60187fb7f/CSW24.txt) separately. From the repository root run

```sh
python3 paper/anc/reproduce.py /path/to/CSW24.txt
```

The driver checks the dictionary and price file digests, replays the game, counts the 5,875 eligible edge spellings, and runs both integer checkers. See [expected results](paper/anc/expected.txt) and [verification notes](paper/anc/README.txt). Add `--serial` if your compiler lacks OpenMP. The full word list is omitted from this repository.

### Replay and search

[Score sheet](audit.txt) · [Move list](witness.moves) · [Prior work](RELATED-WORK.md)

Download [Scrabble-4083.html](Scrabble-4083.html) and open it locally to step through the game. The board was contributed to this project. The move order was reconstructed and verified against every word on every turn.

```sh
python3 run.py
python3 run.py /path/to/CSW24.txt
python3 run.py /path/to/CSW24.txt --all --threads 6
```

The first command checks the replay and the fixed-grid certificate using the 140 included dictionary substrings. The second adds the full 4,898 proof and coordinate-only tests for the 34 turns at 4,083 and 4,084. The third also repeats the schedule sweeps. Those experiments are separate from the global proof.

### Build the paper and explainer

The [LaTeX sources](paper/) include the references and board drawing. From the repository root, run these commands to rebuild both PDFs.

```sh
cd paper
pdflatex main.tex
pdflatex main.tex
pdflatex guide.tex
pdflatex guide.tex
cp main.pdf ../Scrabble-Preprint.pdf
cp guide.pdf ../explainer.pdf
```

## Other reported games

All 55 distinct words in the 4,083 replay pass CSW24. The international list matters here. Eight of those spellings fail the North American NWL23 check. This project uses the international vocabulary with solitaire rules.

The [literature review](RELATED-WORK.md) explains why the published 4,470 and 4,086 games do not raise the lower bound. To replay the former, compare each turn to the printed score and check the restrictions imposed by its layout, run the following command.

```sh
python3 comparisons/Check-Grant.py /path/to/CSW24.txt
```

## Historical verification data

The files under `pricing/` reproduce the earlier 4,999 bound. Its verifier needs no optimization library. It checks the price inequalities, enumerates word histories and considers every eligible outside spelling. Read pricing/checked.txt for the results. The number marked “pass first cutoff” refers to a necessary 4,084-point screen before connection charges. Use a normalized uppercase word list for these direct commands.

```sh
c++ -std=c++20 -O3 -fopenmp pricing/proof.cpp -o proof
OMP_NUM_THREADS=6 ./proof /path/to/words pricing/prices.txt --trace 5000 2>pairs.txt
```

Each trace row has the two ordered words and the bounds in thousandths before and after extra tables. A trace includes pairs at or above the threshold after the initial support test. Evaluation can stop once a pair cannot affect either the threshold count or the maximum. The two-edge calculation is independent of the witness. The earlier calculation includes the 4,950 trace, where 153 pairs remained above the cutoff after tightening, and the 5,000 trace, where none remained. These are upper estimates. Feasibility of the surviving pairs is unknown.

The price file starts with its table count. Each table stores the five-point deduction, 27 bag prices, and 18 × 15 × 27 line prices. Tile order is A–Z followed by blank. For each axis the nine line classes are the two outer lines, the middle and mirrored interior pairs from the outside in. The first three tables are for zero, one and two ×27 plays. Each extra table refines the last case. No training candidate or fixed spelling can eliminate a pair unless the independent integer checker verifies an upper bound.

### Optional price fitting

For new experiments only, pricing/refit.py can append another table fitted to a group of opposing edge spellings. It uses NumPy, highspy, a GNU C++20 toolchain with OpenMP, a little-endian machine and several GB of working memory. Its output must be checked. The supplied certificate is sufficient to verify the result without fitting.

```sh
python3 pricing/refit.py /path/to/CSW24.txt pricing/prices.txt pricing/threshold.txt trial.txt
./proof /path/to/words trial.txt --trace 5000
```

## Separate schedule search

Each input line consists of a name followed by one token per turn. Each tile is three characters giving its row, column (both A to O) and a dot. No letters are fixed. The solver picks a parallel set of full-length runs for early branching. It retains every mandatory perpendicular and temporary word in the inner search. The number of full-length words can be zero. The program expects 100 unique squares.

```sh
c++ -std=c++20 -O3 -fopenmp search.cpp -o search
python3 encode.py witness.moves >example
./search /path/to/words 4083 <example >results
python3 recover.py example results /path/to/words recovered
```

Use a fresh directory for recovered games. The script refuses to replace existing files.

The timing fixes each square's total scoring coefficient. An upper bound adds the full budget of tile prices and, for every vacant cell, the best excess of its contribution over its price. For a fixed letter, a blank can replace its contribution by zero. Count mandatory blanks per letter and subtract the smallest losses. Prune excess demand above two or an upper bound below the cutoff.

At a full assignment of parallel lines, place required blanks at the smallest coefficients. Decompose the remaining tile values into increments between 0, 1, 2, 3, 4, 5, 8 and 10. For each increment, assign the qualifying printed tiles to the largest remaining weights. Allow each spare blank to release an eligible printed tile from a low-weight cell. Independent decisions for different increments can only overestimate the attainable value. The inner search propagates dictionary constraints, joins consistent word assignments, and assigns physical blanks at minimal loss at each leaf. A zero in the best field means no score returned at the cutoff. DONE indicates exhaustive threshold search. A nonzero optional comparison limit can cause OPEN, which proves no upper bound.

The 19,069 named cases in schedules comprise the 19,060 archived schedules plus nine controls, with some identical schedules. File lift records the 4,057 cutoff and full records 4,084. The highest control scored 4,083 and the archived subset reached 4,057. File variations records the additional 1,074 selected tests in alternate. None reached 4,084. Across both inputs there are 20,140 distinct schedules. This evidence is separate from the global proof.

## Fixed-grid certificate

For the witness.board letter grid, partition.cpp assigns central vertical words in H and G8–G11 and the short AS and IS crosses to the central sector. Other words belong to the west or east sector. Each of five junctions H2, G8, H8, G11 and H11 may be supplied along either direction. For each of the 32 masks, incoming tiles can arrive without local support in the receiving sector. The supplier accounts for the actual placement. Each real history projects to these three weaker problems. Maximizing them independently relaxes synchronization. Their sum bounds that mask. The best sum over all masks and all 15 blank assignments is exactly 4,083. The legal witness attains it. The replay and trace are in audit.txt and certificate.txt.
