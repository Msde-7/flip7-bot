# Flip 7 Bot

Four bots play the card game Flip 7 against each other, each with its own strategy. You can watch a game in the terminal or run thousands and see who wins.

## The game

The deck has as many copies of a card as its number, so there are twelve 12s, three 3s and so on, plus a single 0. High cards are worth more, but you are more likely to draw them twice. There is also one each of +2, +4, +6, +8, +10 and x2.

On your turn you take a card or stop. If you draw a number you already have, you bust and get 0 points for the round. Seven different numbers gives 15 extra points and ends the round for everyone. Once someone reaches 200 points, the highest total wins.

![One turn with a hand of 12, 9 and 4](images/turn.png)

The action cards (Freeze, Flip Three and Second Chance) are currently not yet implemented.

## Run it

You need GCC 14 or newer.

```
g++ -std=c++23 -O3 flip7.cpp -o flip7 -lstdc++exp
```

Watch one game.

```
./flip7
```

```text
threshold     29  ####                                    10 9 10 BUST
exact        101  ################+++                     12 11 stay
win odds     170  ############################+++++       7 10 12 +4 stay
monte carlo   97  ################++++++++++++++++++      5 10 x2 9 +2 6 2 4 11

monte carlo wins
```

`#` is points in the bank and `+` is points still at risk.

Play 1,000 games and see who wins the most. This takes a little while because monte carlo is slow.

```
./flip7 1000
```

## Strategies

Every game has four players, one for each strategy. A player's rivals are the other three.

| Name | How it decides |
|---|---|
| threshold | Stops when its number cards add up to 25 |
| exact | Takes a card if that gives more points on average |
| win odds | Takes a card if that gives a better chance to win the game |
| monte carlo | Plays out the rest of the round 100 times each way and picks the better one |

![Four strategies looking at the same hand](images/strategies.png)

## Who wins

![Win rates for the four strategies](images/wins.png)

Win odds comes out on top because it also looks at the other players. It takes risks when it is behind and plays safe when it is ahead.

Monte carlo comes second. It looks at the other players too, but it goes by only 100 random tries, so close calls partly come down to luck.
