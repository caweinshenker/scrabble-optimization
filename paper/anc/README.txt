Bounding the maximum score in solitaire Scrabble with a fixed lexicon

The two C++20 programs verify the upper certificate. They use different
algorithms to enumerate earlier runs. The Python replay verifies the
lower certificate. The optimizer that suggested the prices is not
required for verification.

From the root of the source archive, use Python 3.10+ and a C++20 compiler.

    python3 anc/reproduce.py /path/to/CSW24.txt

Choose --threads 6 to set a thread count or --serial to omit OpenMP.
Set the CXX environment variable to choose a compiler other than g++.
To see all scored words and bonuses by turn, run

    python3 anc/verify.py anc/witness.moves /path/to/CSW24.txt --expect 4083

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
