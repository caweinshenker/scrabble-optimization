# Regenerating the two-edge prices

Use [caweinshenker/scrabble-optimization at commit `ab94ff90a03cefffdcbfec839921d6c77a03d219`](https://github.com/caweinshenker/scrabble-optimization/tree/ab94ff90a03cefffdcbfec839921d6c77a03d219), a bare CSW24 file, and a fresh output path. The driver reads the original `paper/anc/prices.txt`, `pricing/prepare.cpp` and `pricing/common.hpp`. It checks the price book, preparation sources, starting data and normalized lexicon digests. Compilation and the word catalogue are temporary. Allow several gigabytes of RAM and at least 1 GB of temporary disk space. Tested components used GCC, Python 3.12, NumPy 2.3.5 and highspy 1.16.1. Run the following from this directory.

```sh
python3 refit.py /path/to/4935-repository /path/to/CSW24.txt /path/to/new-output --passes 3
```

The two unaffected cases come straight from the previous price book. The starting point for case 2 was an intermediate optimization checkpoint worth 4,933.948. For reproducibility `start.delta` records how to reach it directly from the previous certificate. The first row gives the 27 bag-price differences. The next 225 rows give the directional price differences for the row traversal in board reading order. All are integer thousandths. The column price at a crossing equals the bag price less the row price.

Each pass varies the 27 bag prices and 6,075 row prices within a box around the preceding integer solution. The LP also assigns a nonnegative weight to each of the 16 boundaries in each line. For a run occupying [x,y), the weights from x through y plus the physical prices must cover its adjusted gross score. Two runs separated by an empty cell use disjoint boundary sets. Minimizing the bag cost and all 480 boundary weights therefore searches for a smaller certificate.

The oracle adds inequalities for the most competitive histories, including the cheaper blank option. A terminal record that stays negative throughout the box cannot raise the clipped interval bound. A word of length n can gain at most n times the radius on a row and twice that on a column. No fixed choice of edge word enters the program. Rounding the final prices and recomputing all maxima and the line packing gives the integer result. The upstream five-point rule, 500-point reserve and word recurrence are unchanged.

| Pass | Radius in thousandths | Evaluated total in thousandths | SHA-256 of price file |
|---|---:|---:|---|
| 1 | 1,100 | 4,923,481 | `efddfc1db40e9390c5324088ab3f48cfebdf5a7333a17e3f14d8ce81b990017e` |
| 2 | 2,450 | 4,910,173 | `94731e5cd0398a2fcf5736f505091d9045f5f1ae3844bf16d3363a7dcaa7b19c` |
| 3 narrow | 900 | 4,906,909 | `5abfcbbfcaaaeda5d4c73bcfc2a0314942f539b5464535a5e59663f10548b21d` |
| 3 | 4,900 | 4,898,169 | `813d01f31ff4deaabd05776a9773471670034ee43877312af8c069aa5a48fe8e` |

The standard third pass uses a 4,900-unit radius. This larger fit drops slack inequalities at four intermediate iterations and subsamples very large batches of separation cuts. The alternate smaller third-pass run uses `--passes 3 --narrow` for a 900-unit radius without pruning. Both start at the second pass.

Floating-point solver versions may yield different valid suggestions. The fit is outside the proof. Use the independent integer checker on the new prices and regenerate all interval and certification files before claiming a result. The LP progress column is an optimization diagnostic and cannot certify the score of any particular game.
