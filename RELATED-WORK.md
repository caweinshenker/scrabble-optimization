# Prior work and comparability

This project asks for the total score of a single player using the standard English bag and the specified CSW24 transcription. A construction can raise the lower bound only if its entire history is legal, including every temporary word and cross. An upper bound must cover every legal history.

## A comparable game

Nathan Hedt won [Alphabet City Light](https://azspcs.com/Contest/AlphabetCityLight/FinalReport) in 2014 with 4,037 points. The final report also lists his later 4,054-point game. Both of those scores survived replay against this project's word list. The [4,084-point example](paper/anc/scores.txt) is 30 points above that post-contest result. This comparison makes no claim of a world record.

## Larger scores and the word list

In [A 4470-Point Scrabble Game](https://digitalcommons.butler.edu/wordways/vol42/iss4/11/) (Word Ways, 2009, pp. 259–260), Jeff Grant draws on several historical and specialist dictionaries. His second turn forms ELAEINE, absent from CSW24. The full reconstruction finds 39 unlisted spellings among 68, including JACKPUDDINGHOOD, FREQUENTATIVELY and BENZOXYCAMPHORS.

The diagram omits an I. The score sheet places it above TY on turn 26, which puts it on the double-letter square G13. That scores 7 instead of the printed 6. The other 27 turns agree, giving 4,471 when vocabulary is unrestricted. The dictionary mismatch rules the game out either way.

Peter Norvig's [MaxScrabble](https://github.com/norvig/MaxScrabble) uses a different vocabulary. A [4,086-point submission](https://github.com/norvig/MaxScrabble/pull/1) to that project scores 4,086 with the [word list used in that submission](https://github.com/ehcheng/MaxScrabble/blob/6150af8ea10398107724b20f1c506e091de9c4e3/enable_web2.txt). Ten of its 33 distinct spellings fail this project's word list, starting with CENTENA. Its score therefore cannot raise this lower bound.

On 1 January 2027 we checked [two additional games](comparisons/maxscrabble/README.md). One scores 4,094 against the 4,046 baseline on Norvig’s list. The other scores 4,097 on the list from the 4,086 submission. Neither passes CSW24 or the other MaxScrabble dictionary.

## Bounds for other problems

[Root's 1983 article](https://digitalcommons.butler.edu/wordways/vol16/iss1/13/) describes a 5,876-point construction allowing arbitrary strings. A. J. Stanley's [Bounding Solitaire Scrabble Scores](https://alastairstanley.com/scrabble.pdf) (2020) conjectures 5,898 when future words are unrestricted. Neither result establishes a tighter ceiling for the specific dictionary here.

The 31 December 2026 review of academic indexes, Word Ways, contest archives and public code found no stronger external certificate under these rules. This project subsequently improved its replay from 4,083 to 4,084. The search was not exhaustive. It does not establish priority or independent peer review.

## Sources and checks

Reviewed on 31 December 2026. Searches included OpenAlex, Crossref, arXiv, Word Ways, AZsPCs and GitHub. The review covered total game bounds and replayable constructions with free tile selection. A game with a different dictionary can be checked if the full turn history is available. A high-scoring single move cannot establish a complete-game bound.

- [Alphabet City Light rules](https://azspcs.com/Contest/AlphabetCityLight) establish the no-rack variant and penalty for leftovers. The [2014 final report](https://azspcs.com/Contest/AlphabetCityLight/FinalReport) gives move sequences. The 4,054 game uses all 100 tiles in 33 plays.
- [The 4,086 game at a pinned revision](https://github.com/ehcheng/MaxScrabble/blob/6150af8ea10398107724b20f1c506e091de9c4e3/game_4086.txt) uses all 100 tiles in 26 turns. The verifier from the same revision accepts every move with its supplied word list. The ten distinct unlisted spellings were AGRAFFEE, ANTIQUIST, CENTENA, CENTENAR, FI, IE, JACKPUDDINGHOOD, PU, TOWERLET and YR.
- [Kyle Corbin (1982)](https://digitalcommons.butler.edu/wordways/vol15/iss2/9/) discusses a 4,001-point construction using Webster's Second. [The article preview](https://paperity.org/p/83356143/the-highest-scoring-scrabble-game) identifies the dictionary.
- [Lampis, Mitsou and Sołtys (2012)](https://arxiv.org/abs/1201.5298) prove a complexity result for a derandomized model. [Gahlot, Bhati and Vyas (2022)](https://doi.org/10.1007/978-981-19-2394-4_70) address move selection from a rack. Neither gives a numerical ceiling for this solitaire problem.
- [Grant’s text and bibliography](https://paperity.org/p/83249578/a-4470-point-scrabble-game) identify the sources for his spellings. His [earlier game](https://paperity.org/p/83105917/a-4454-point-scrabble-game) replays to 4,454 with 36 unlisted words. [Root and Hedt](https://digitalcommons.butler.edu/wordways/vol36/iss2/19/) also identify BENZOXYCAMPHORS in that game.
- The [official Collins two-letter list](https://scrabble.collinsdictionary.com/word-lists/two-letter-words-in-scrabble/) and a [North American NWL23 list](https://www.charlottescrabble.org/study/nwl-2023-2s.pdf) both exclude JE and KE, which Grant forms on turn 4.
- [Valla’s single-move study](https://github.com/MathiasValla/scrabble-records) treats a different objective. The [Dutch 4,796-point construction](https://github.com/boblucas/scrabble4/blob/cfb090e927916d8e9559b554dfcfad83a4dc2ccc/experiments/results/maxgame_BEST.json) uses a different language and tile supply.
- The dictionary input is a [third-party CSW24 transcription](https://github.com/Josephacoyne/wordmaster_-csw24-trainer). The program checks its normalized SHA-256 digest. The result is specific to that input and does not certify the transcription against a licensed edition.

## Dictionary cross-check

The board admits words of length 2 through 15. Within that range, the 280,887 distinct entries in the normalized input match the CSW24 data from the [Woogles client](https://github.com/woogles-io/liwords/blob/master/liwords-ui/src/wasm/loader.ts) exactly. The corresponding NWL23 data contains 196,601 entries. The comparisons below count distinct unlisted spellings across the whole game, including temporary words.

| Replay | Distinct words | Absent from CSW24 | Absent from NWL23 |
|---|---:|---:|---:|
| Current 4,084 | 52 | 0 | Unchecked |
| Contributed 4,083 | 55 | 0 | 8 |
| MaxScrabble 4,094 | 32 | 8 | Unchecked |
| MaxScrabble 4,097 | 34 | 11 | Unchecked |
| MaxScrabble 4,086 | 33 | 10 | 11 |
| Grant 4,454 | 66 | 36 | 37 |
| Grant 4,470 as printed | 68 | 39 | 40 |

NWL23 excludes DI, EE, IRRISION, JA, KAI, UG, UNDERJAWED and WOOT in the 4,083 replay. The [North American list](https://www.naspa.games/w/NWL2023) is a separate vocabulary. This project makes no assertion about the highest score under that list.

## What can be salvaged from Grant’s layout?

[Check-Grant.py](comparisons/Check-Grant.py) reproduces both calculations below using integer arithmetic. Run it with the same word file used for the full proof. With no argument it checks tile counts, geometry and scoring only.

**Same placements on each of 28 turns.** Each square has a fixed scoring coefficient. Assign a price to each printed tile, with zero for blanks. Restore the bag price once, then maximize each tile’s contribution above its price, rounding negative differences up to zero. Require the three full rows and all of their earlier scored fragments to be legal. Let all other squares take any letters. The bag price is 1,576 points. The largest excesses for rows 1, 8 and 15 are 666.125, 233.250 and 667.125. Add 198 for the remaining squares and 550 for seven-tile bonuses. The sum is 3,890.500, so the integer score cannot exceed 3,890 for this particular schedule.

**Same occupied squares in any order.** Compare disjoint groups of rows with all legal spellings. Nearby row pairs must respect the bag, two-letter vertical words and parts of longer crossings. Rows 1 and 2 require at least 10 changes, rows 8 and 9 at least 11 and rows 14 and 15 at least 14. Other horizontal words require seven more. Thus at least 42 of the 100 displayed letters must change. This does not establish whether a legal fill exists.
