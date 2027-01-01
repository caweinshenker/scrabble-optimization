# Two MaxScrabble games

Each file contains a move list followed by the final board. Coordinates are zero-based row and column. A means across and D means down. A lowercase letter is a blank. Both games place all 100 tiles, with 12 seven-tile bonuses over 26 turns.

| Replay | Word list | Earlier score | Improvement |
|---|---|---:|---:|
| [4,094](game_4094.txt) | [big_clean.txt](https://github.com/norvig/MaxScrabble/blob/fb4d528ca49164cdb8f19342b1bf91e0fc652fbf/big_clean.txt) | [4,046](https://github.com/norvig/MaxScrabble/tree/fb4d528ca49164cdb8f19342b1bf91e0fc652fbf) | 48 |
| [4,097](game_4097.txt) | [enable_web2.txt](https://github.com/ehcheng/MaxScrabble/blob/6150af8ea10398107724b20f1c506e091de9c4e3/enable_web2.txt) | [4,086](https://github.com/ehcheng/MaxScrabble/blob/6150af8ea10398107724b20f1c506e091de9c4e3/game_4086.txt) | 11 |

Download the two raw word lists above and [ehcheng’s independent verifier](https://github.com/ehcheng/MaxScrabble/blob/6150af8ea10398107724b20f1c506e091de9c4e3/verify.py) into this directory. From here, run

```sh
python3 verify.py game_4094.txt big_clean.txt
python3 verify.py game_4097.txt enable_web2.txt
```

The expected totals are 4,094 and 4,097, respectively, with no leftover tiles. The two lists are incompatible. The first game uses NATALIST, absent from the second list. The second uses PU, absent from the first. Both open with CENTENA, absent from the CSW24 transcription used in the paper.

Thanks to Peter Norvig for [MaxScrabble](https://github.com/norvig/MaxScrabble) and to ehcheng for [the 4,086 game and verifier](https://github.com/norvig/MaxScrabble/pull/1).
