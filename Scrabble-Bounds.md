> **Earlier result.** The [current preprint](Scrabble-Preprint.pdf) lowers the global ceiling to 4,935. The calculation below documents the previous 4,999 bound.

# The maximum score in solitaire Scrabble

**4,083 ≤ maximum ≤ 4,999**

A legal 34-turn game scores 4,083. A computer-assisted proof rules out 5,000 or more for the rules and dictionary below. The exact maximum remains open. The upper bound allows some incompatible plays, so no game scoring 4,999 is implied.

## The decisive geometric restriction

A **×27 play** covers three unused triple-word squares in a single word. The three premiums multiply. Such a word must span a full outside row or column, placing its two corners and its midpoint on that turn. Two of these plays cannot share a corner. Each premium works only once, and one turn cannot place fresh tiles on two perpendicular edges.

Consequently there can be zero, one or two ×27 plays. In the last case the edges must be opposite. Transposing the board preserves the premiums and reading order. We can analyze the special edges as horizontal without reversing any word. Neither the middle line nor its length is prescribed.

| ×27 plays | Previous ceiling | New estimate | Integer ceiling |
|---|---:|---:|---:|
| None | 4,408 | 3,944.884 | 3,944 |
| One | 5,024 | 4,690.993 | 4,690 |
| Two, opposite edges | 5,403 | 4,999.565 | 4,999 |

The three cases exhaust the game. Their largest estimate is 4,999.565. Since scores are integers, the largest possible score is at most **4,999**. Every game beating 4,083 needs at least one ×27 play. A score of 4,691 or more requires two.

## Does the proof cover any layout?

Yes. Every legal game supplies a row history and a column history of the kind enumerated below. Some combinations that the calculation permits cannot occur together on a real board. This extra freedom can only raise the ceiling. The separate search of selected move schedules plays no role in the upper bound.

## Rules and scope

Play on the standard 15 × 15 board with the English 100-tile bag. Choose up to seven available tiles per turn, as in [Alphabet City Light](https://azspcs.com/Contest/AlphabetCityLight). Open with a word covering H8. Each later play connects to the board. Every word formed must be in the specified CSW24 list. A blank keeps its assigned letter and scores zero. Apply premiums only to fresh tiles. Award 50 for placing seven tiles. Deduct unused face values at the end.

The upper bound permits unfinished boards and drops this final penalty. The witness uses all 100 tiles, so the interval also holds if finishing the bag is mandatory.

---

# Bounding every possible line

## Count each scored word once

Project a game onto all 15 rows and all 15 columns. Each word score belongs to the line on which it is read. A play that adds several tiles to one line contributes at most one fresh tile to each perpendicular line. Credit a seven-tile bonus only on the line receiving all seven.

For the calculation, deduct five points per fresh tile in any event placing at least two tiles on that line. A tile can be charged this way on at most one axis. Restoring **500 points** for the full board therefore covers every deduction, even if the game uses fewer tiles.

## Work backward through each word

For each possible final word and start square, enumerate each nonempty set P of at most seven positions played last. Removing P leaves disjoint earlier runs. Each is a single letter or a shorter dictionary word. No earlier placement could have spanned a still-empty gap. The checker can therefore process words by increasing length.

Let k be the size of P, m the product of word premiums in P, and F the sum of printed face values over the whole word, including letter premiums only in P. The adjusted contribution of this final event is bounded by

**max(1, m × F + 50 × [k = 7] − 5 × k × [k ≥ 2]).**

Brackets evaluate to one or zero. The floor at one lets zero mark an impossible word history. Add the best earlier history for each old run, with zero for an isolated tile. Maximize over the splits, keeping terminal multipliers separate for blank accounting. Reject a spelling requiring more than two blanks even in isolation.

## Which multipliers are possible?

| ×27 plays | Outer rows | Outer columns | Middle row | Middle column |
|---|---|---|---|---|
| None | ≤9 | ≤9 | ≤9 | ≤9 |
| One | 27 and ≤9 | ≤9 | ≤9 | ≤3 |
| Two | Both 27 | ≤3 | ≤9 | ≤3 |

H8 is placed on the opening turn. Seven tiles cannot span H8 and a boundary triple-word square on that turn. A special edge consumes the touching triple-word premium of the middle column. Two special edges also supply all four corners. Their placements appear as single-tile arrivals in the outer columns. Each other interior line has at most two double-word squares.

---

# Enforcing the common tile supply

## A price inequality for every square

For each physical tile type a, including a blank, set a nonnegative bag price B(a). At each square p assign signed row and column prices R(p,a) and C(p,a). The checker verifies all 225 × 27 inequalities

**R(p,a) + C(p,a) ≤ B(a).**

Subtract the local prices from the line scores. Restore the full budget, the sum of B(a) times the number of copies in the bag. Every real game pays at most this amount, since a physical tile occupies one square in both projections. Prices are integer thousandths of a point.

For a letter of value v in a run with terminal multiplier m, take the cheaper of its local printed price and the local blank price plus m × v. A blank loses at least that much score in the terminal word alone. Earlier uses and letter premiums can only increase the loss. Choosing independently permits extra possibilities and preserves an upper bound.

## Combining runs on a line

For a selected interval, take the best adjusted history for any spelling, minus its local prices. A singleton has no word score. Two final runs on the same line must have a gap. For each prefix, maximize over leaving its last cell empty or ending a run there and adding the best prefix before the gap. This covers every occupancy pattern, including an empty line.

Adding the 30 line maxima, the bag budget and the 500-point reserve gives a first bound. The new prices distinguish location and individual tile types. A linear program proposed them. The proof only uses integer checks of the proposed tables.

| ×27 plays | Bag budget | Priced lines | Reserve | First bound |
|---|---:|---:|---:|---:|
| None | 3,334.030 | 110.854 | 500 | 3,944.884 |
| One | 3,371.616 | 819.397 | 500 | 4,691.013 |
| Two | 3,148.272 | 1,363.071 | 500 | 5,011.343 |

The first row is already below the witness. The other two require a stronger test. In particular, the separate line maxima can demand different letters on the same edge square. The next step forces agreement at those crossings and checks the cost of connecting each edge to the board.

---

# Joining edges to their crossings

## Branch over every eligible spelling

Of 5,956 words of length 15, 5,875 survive the ×27 history test. The one-edge case tries both sides for every word, giving 11,750 choices. The two-edge case tries **5,875² = 34,515,625 ordered pairs**, including both orders. Nothing fixes the central spelling.

For every perpendicular line, the checker recomputes the best score consistent with the required endpoint letters. The endpoints can lie in a single spanning word or in separate runs with a gap. Singletons are allowed. The one-edge case fixes just one end. Its price table also checks that exchanging which outer row is special preserves the crossing inequalities.

Charge the full bag price for each special-edge tile and remove the local charge at its perpendicular endpoint. This preserves the price inequality. If an edge letter of value v is blank, the net change from counting a printed tile is at most B(letter) − B(blank) − 27 × v. The primary table enforces required blank substitutions across the chosen edges, rejects shortages exceeding two, then allows the best remaining optional substitutions. Extra tables can relax this limit.

## Charge for necessary connections

Just before a ×27 play, every old run on that edge must have an inward neighbor somewhere along the run. Otherwise the run is isolated from H8. This applies even to an old single tile. Connections present at that time are still present in the final grid.

For each perpendicular line, measure the drop in its upper estimate if it must provide a neighbor for the first edge, the second edge, or both. Call the three drops L, R and J. Choose nonnegative charges l and r satisfying

**l ≤ L,    r ≤ R,    l + r ≤ J.**

For an old run, subtract the smallest applicable charge along that run. Runs on one edge are disjoint. When two edges use the same crossing, the joint inequality prevents double counting. For each possible final placement, include its loss relative to the best edge history. Take the least combined loss over placements. The checker also tests charging each side alone and keeps the strongest safe deduction.

## Why pruning is valid

Each added test can only lower an estimate or leave it unchanged. A branch below the best upper estimate already retained cannot raise the maximum of those estimates. For the threshold audit, the checker still evaluates every branch that could meet the requested threshold. Each additional price table gives an independent upper bound. Taking the minimum for each pair and then the maximum over pairs covers every game.

---

# The last four cases at 5,000

After the first price table, the endpoint checks and the connection test, four ordered pairs still have estimates of at least 5,000. The checker applies additional tables to these cases. Each number below is an upper estimate, with all interior layouts and move orders still allowed.

| First edge | Opposite edge | Before | After |
|---|---|---:|---:|
| MICROTECHNIQUES | OXYPHENBUTAZONE | 5,007.704 | 4,972.165 |
| OXYPHENBUTAZONE | MICROTECHNIQUES | 5,001.597 | 4,967.509 |
| MICROTECHNIQUES | DEMYTHOLOGIZING | 5,003.066 | 4,970.191 |
| OXYPHENBUTAZONE | DISQUISITIONARY | 5,001.131 | 4,989.881 |

The largest remaining estimate is **4,999.565** for NONQUANTIFIABLE followed by OXYPHENBUTAZONE. Even that pair falls short of 5,000. The one-edge maximum is 4,690.993. This completes the computer-assisted upper bound. The next page gives the lower bound.

## How to verify the computation

The proof uses the CSW24 transcription in Josephacoyne/wordmaster_-csw24-trainer, file CSW24.txt. It has 280,887 distinct entries, including OXYPHENBUTAZONE. Normalize to unique uppercase ASCII words in alphabetical order, one per line with a final newline. The SHA-256 digest is

`4200a40a888042ac4fa95d42ed3de82952301401df62c395180cdc2e67d63893`

For lengths 2 through 15, the input matched the Woogles CSW24 word set exactly. With Python 3.10+, a C++20 compiler and the matching file, run this from the project root. Add `--serial` if OpenMP is unavailable.

`python3 run.py /path/to/CSW24.txt`

The integer checker in pricing/proof.cpp rebuilds the word histories and tests pricing/prices.txt. Its expected output is in pricing/checked.txt. The four rows above are recorded in pricing/threshold.txt in thousandths. The repository omits the full word list. Without it, running the script with no argument checks only the replay and fixed grid against an included list of relevant substrings.

## What remains open

The computer checks the finite cases in the proof. No manual enumeration is claimed. Interior lines can still disagree about letters or timing. To establish 4,083 as optimal, one must exclude every game reaching 4,084. A separate scan of selected turn schedules does not settle that question.

---

# A witness worth 4,083

This is a verified move order for a contributed board. Numbers before letters mean across. Letters before numbers mean down. Lowercase letters mark the two blanks, S at E2 and F at B7. Each move gives the full word, including any tiles already present.

| Turn | Move | Gain | Total | Turn | Move | Gain | Total |
|---:|---|---:|---:|---:|---|---:|---:|
| 1 | 8B LAWLIKE | 86 | 86 | 18 | 11E VALIDATE | 106 | 2,061 |
| 2 | H3 PROGRESS | 62 | 148 | 19 | L10 WE | 5 | 2,066 |
| 3 | H1 UNPROGRESSIVELY | 302 | 450 | 20 | L9 AWE | 6 | 2,072 |
| 4 | 2A IRRIsION | 68 | 518 | 21 | M8 ABODING | 104 | 2,176 |
| 5 | B1 ER | 2 | 520 | 22 | L3 UNDERJAWED | 193 | 2,369 |
| 6 | B7 fLOATAGE | 70 | 590 | 23 | N7 EM | 16 | 2,385 |
| 7 | 7A Ef | 1 | 591 | 24 | 6N FE | 29 | 2,414 |
| 8 | A6 TE | 2 | 593 | 25 | O5 HE | 5 | 2,419 |
| 9 | A4 ROTE | 5 | 598 | 26 | O5 HEN | 8 | 2,427 |
| 10 | 9A HO | 5 | 603 | 27 | 10L WOO | 8 | 2,435 |
| 11 | 11A IT | 2 | 605 | 28 | O9 UT | 9 | 2,444 |
| 12 | 14A EE | 2 | 607 | 29 | O9 UTA | 3 | 2,447 |
| 13 | 12B AT | 2 | 609 | 30 | 12L DIT | 4 | 2,451 |
| 14 | A1 MICROTECHNIQUES | 1,301 | 1,910 | 31 | N14 IF | 16 | 2,467 |
| 15 | 12A QATS | 26 | 1,936 | 32 | O13 ON | 6 | 2,473 |
| 16 | 9G AS | 10 | 1,946 | 33 | O1 OXYPHENBUTAZONE | 1,592 | 4,065 |
| 17 | 10G IS | 9 | 1,955 | 34 | 2N EX | 18 | 4,083 |

## Checking the total

The 34 turns use the full bag. The 56 scored words contribute 3,583 points. Ten plays use seven fresh tiles, earning 500 more. The result is **3,583 + 500 = 4,083**.

On turn 33, OXYPHENBUTAZONE scores 1,458. JAMB, DITZ and FE add 45, 24 and 15. The bingo adds 50, bringing the turn to 1,592 and the running score to 4,065. EX then adds 18.

A separate fixed-grid calculation allows all move orders and all 15 blank assignments for these letters. It bounds that grid at 4,083. The witness alone suffices for the global lower bound.

---

# Prior work and comparability

This project asks for the total score of a single player using the standard English bag and the specified CSW24 transcription. A construction can raise the lower bound only if its entire history is legal, including every temporary word and cross. An upper bound must cover every legal history.

## A comparable game

Nathan Hedt won [Alphabet City Light](https://azspcs.com/Contest/AlphabetCityLight/FinalReport) in 2014 with 4,037 points. The final report also lists his later 4,054-point game. Both of those scores survived replay against this project's word list. The 4,083-point example here is 29 points above that post-contest result. This comparison makes no claim of a world record.

## Larger scores and the word list

In [A 4470-Point Scrabble Game](https://digitalcommons.butler.edu/wordways/vol42/iss4/11/) (Word Ways, 2009, pp. 259–260), Jeff Grant draws on several historical and specialist dictionaries. His second turn forms ELAEINE, absent from CSW24. The full reconstruction finds 39 unlisted spellings among 68, including JACKPUDDINGHOOD, FREQUENTATIVELY and BENZOXYCAMPHORS.

The diagram omits an I. The score sheet places it above TY on turn 26, which puts it on the double-letter square G13. That scores 7 instead of the printed 6. The other 27 turns agree, giving 4,471 when vocabulary is unrestricted. The dictionary mismatch rules the game out either way.

Peter Norvig's [MaxScrabble](https://github.com/norvig/MaxScrabble) uses a different vocabulary. A [4,086-point submission](https://github.com/norvig/MaxScrabble/pull/1) to that project does score 4,086 when word membership is ignored. Ten of its 33 distinct spellings fail this project's word list, starting with CENTENA. Its score therefore cannot raise this lower bound.

## Bounds for other problems

[Root's 1983 article](https://digitalcommons.butler.edu/wordways/vol16/iss1/13/) describes a 5,876-point construction allowing arbitrary strings. A. J. Stanley's [Bounding Solitaire Scrabble Scores](https://alastairstanley.com/scrabble.pdf) (2020) conjectures 5,898 when future words are unrestricted. Neither result establishes a tighter ceiling for the specific dictionary here.

A search of academic indexes, Word Ways, contest archives and public code found no tighter published upper bound and no verifiable game above 4,083 under these rules. The search was not exhaustive. It does not establish priority or independent peer review.
