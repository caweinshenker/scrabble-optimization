Bounding the maximum score in solitaire Scrabble with a fixed lexicon

The two C++20 programs here verify the 4,898 line bound in Section 6.
They use different algorithms to enumerate earlier runs. The Python
replay checks the 4,084 lower certificate. The optimizer that suggested the prices is not
required for verification.

From the paper/ directory, use Python 3.10+ and a C++20 compiler.

    python3 anc/reproduce.py /path/to/CSW24.txt

Choose --threads 6 to set a thread count or --serial to omit OpenMP.
Set the CXX environment variable to choose a compiler other than g++.
To see all scored words and bonuses by turn, run

    python3 anc/verify.py anc/witness.moves /path/to/CSW24.txt --expect 4084
    node anc/verify.cjs anc/witness.moves /path/to/CSW24.txt 4084

The second replay is optional and uses Node.js. Both commands read
the full word list. Scores by turn are in anc/scores.txt. The blanks
are lowercase n at B11 and M13. A number followed by a letter means
across, and a letter followed by a number means down.

To verify both fixed-grid optima (Appendix A) and the refined global
ceiling of 4,876 (Section 7), run from the repository root

    python3 run.py /path/to/CSW24.txt
    python3 endpoints/verify.py /path/to/CSW24.txt

The first command also verifies that anc/relevant.txt contains every
dictionary substring on the 4,084 board. Running python3 run.py with
no argument checks both grids against the supplied subsets only.

The full lexicon is omitted. The exact transcription is identified at
https://github.com/Josephacoyne/wordmaster_-csw24-trainer/blob/a0c6d0527bea0971e07ad724e4e001c60187fb7f/CSW24.txt

The driver uppercases and sorts the distinct words and checks the
SHA-256 digest specified in Appendix B. It checks the price file byte
for byte, so preserve its LF line endings. It does not download data.

The order of the 30 line maxima in expected.txt is row 1 through row 15,
then column A through column O. Units are thousandths of one point.
For the single special edge, the verifier tests swapping the two outer
row price arrays while leaving the column prices fixed.

The MIT license in this directory applies to the verification software.
