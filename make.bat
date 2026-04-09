gcc osu-split.c -o osu-split.exe -Wall -Wextra -O3 -static -std=c11
osu-split
osu-split ex1.osu
osu-split ex1.osu -ln
osu-split ex1.osu 4
osu-split ex1.osu 4 -ln
osu-split ex1.osu -ln 4
osu-split ex1.osu -3,1,2
osu-split ex1.osu -3,1,2 -ln
