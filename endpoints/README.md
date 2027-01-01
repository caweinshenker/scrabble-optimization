# Bounding two opposite edges together

**Every score is at most 4,876** for the [preprint's rules and word list](../Scrabble-Preprint.pdf). The lower certificate is the [4,084-point replay](../paper/anc/scores.txt). The gap between those certificates is 792 points. No construction at 4,876 is claimed.

Section 7 of the preprint describes this integer calculation. The archived Lean certificate verifies [4,083, 4,898]. The endpoint refinement below has been checked by two C++ programs and has not been formalized in Lean.

## What changes

The preprint’s initial bound gives an independent maximum to each row and column, subject to tile prices. Its best spellings on crossing lines may disagree. When a game contains two plays with word multiplier 27, the two opposite edges determine the first and last displayed letters of **every** perpendicular line. Requiring those letters to agree rules out some incompatible maxima. It also lets the proof charge for blanks that the two words require jointly.

The preprint proves the other cases give at most 3,944 and 4,691 points. For the remaining case, transpose if necessary to put the two plays across the top and bottom edges. This preserves reading direction, word scores and legality. Each of those words spans the full board on its last scoring event because it uses all three fresh triple-word squares on that edge. Let their ordered spellings be $u,v$. The two need not occur in that order.

## Proof of the refinement

Let $S$ denote the game score in points. Face values are in points. Prices and the bounds $G,R,C,L,F$ below are in thousandths of a point. For a price table $p$, write $b_t$ for the bag price of physical tile $t$, $B_t$ for its count, and $f_a$ for the face value of letter $a$. The blank tile is $*$. Use the same word-history recurrence, five-point charge, stock budget and separated-run packing as in the preprint.

1. Let $G(w)$ be the maximum unpriced history for spelling $w$ ending in an event of multiplier 27, including the charge adjustment. The preprint's history argument upper-bounds the actual adjusted score by this quantity less at least $27000 f_a$ for each blank displaying $a$. That blank necessarily scores zero in the last 27-fold event. Earlier events and any extra letter premiums can only increase the loss.
2. Pay the entire bag price of each edge tile on its edge. Charge zero for that tile on its column and ignore the extra score loss a blank may cause there. All other squares keep their row and column prices. This still satisfies the crossing inequality for the physical tile, including a blank.
3. If $n_a$ copies of $a$ appear in $u,v$, at least $d_a=\max(0,n_a-B_a)$ must be blanks. Discard the pair when $\sum_a d_a>2$. Otherwise a lower bound on the two edges' total price plus blank loss is

$$
L_p(u,v)=\sum_a\left[(n_a-d_a)b_a+d_a(b_*+27000 f_a)\right].
$$

Every supplied two-edge table satisfies $b_a\le b_*+27000 f_a$, so an optional additional blank never reduces this charge. The mask checker verifies the inequality directly. The prefix checker starts with the cheaper option per letter and deducts the minimum mandatory loss relative to it.

4. Compute $R_p$ as the sum of the 13 interior row bounds. Let $C_{p,j}(a,b)$ be the column bound requiring letters $a,b$ at its two ends. Either one run spans all 15 cells, or the two endpoint runs are separated by at least one empty cell. A run of length one scores zero. For distinct runs, pack any interior runs with a gap on both sides. The prefix checker conditions a left-to-right recurrence on the first letter and appends a last run with the required final letter. The mask checker enumerates the two endpoint run lengths and looks up an interval packing between them. Both allow all valid choices.
5. For every legal game with these edge spellings, apply the preprint's accounting inequality to get

$$
1000 S \le F_p(u,v)=500000+\sum_t B_t b_t + R_p + G(u)+G(v)-L_p(u,v)
+\sum_{j=1}^{15} C_{p,j}(u_j,v_j).
$$

The reserve is the same 100 tiles times five points as in the preprint. All price tables cover the same games. Taking the minimum **for each pair** is valid even if a different table wins for each one. Taking the maximum over all remaining pairs covers every possible game. No particular 15-letter spelling or interior geometry was fixed.

## Finite calculation

There are 5,875 eligible spellings on each edge. Of the 34,515,625 ordered pairs, 32,160,536 pass the necessary stock test. The two programs agree on

$$
\max_{u,v}\min_p F_p(u,v)=4876236.
$$

Dividing by 1,000 gives 4,876.236 points. Rounding down to an integer and comparing with the zero- and one-edge cases gives the stated bound.

The first two tables in [books.txt](books.txt) are the unmodified zero- and one-edge tables. The remaining 5 cover the two-edge case. Each uses the preprint's file format. To find supplementary tables, we fit prices on groups of promising pairs split by the presence of Q on the top edge. In verification every table is valid for every pair. A complete check uses the pinned dictionary and the integers alone. The search heuristics, floating-point optimizer and candidate cutoffs have no role in the proof.

## Reproduce

From the repository root, with Python 3.10+ and a C++20 compiler, run

```sh
python3 endpoints/verify.py /path/to/CSW24.txt --threads 4
```

Use `--threads 1` if OpenMP is unavailable. The driver validates the normalized dictionary and certificate digests, compiles [prefix.cpp](prefix.cpp) and [mask.cpp](mask.cpp) in a temporary directory, and checks their counts and exact results. The mask checker can stop evaluating a pair once a table bounds it by the current maximum. Both programs derive their own word histories. The full word list is supplied separately.
