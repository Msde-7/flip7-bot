# Flip 7 Bot

Three bots play the card game Flip 7 against each other, each with its own strategy. You can watch a game in the terminal or run thousands and see who wins.

## The game

The deck has as many copies of a card as its number, so there are twelve 12s, three 3s and so on, plus a single 0. High cards are worth more, but you are more likely to draw them twice. There is also one each of +2, +4, +6, +8, +10 and x2.

On your turn you take a card or stop. If you draw a number you already have, you bust and get 0 points for the round. Seven different numbers gives 15 extra points and ends the round for everyone. Once someone reaches 200 points, the highest total wins.

![One turn with a hand of 12, 9 and 4](images/turn.svg)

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
threshold  109  ##################                      +6 11 11 BUST
exact      157  ##########################+++++         10 9 12 stay
win odds   175  #############################+++++      8 10 12 stay

win odds wins
```

`#` is points in the bank and `+` is points still at risk.

Play 10,000 games and see who wins the most.

```
./flip7 10000
```

## Strategies

Every game has three players, one for each strategy. A player's rivals are the other two.

| Name | How it decides |
|---|---|
| threshold | Stops when its number cards add up to 25 |
| exact | Takes a card if that gives more points on average |
| win odds | Takes a card if that gives a better chance to win the game |

![Three strategies looking at the same hand](images/strategies.svg)

## Who wins

![Win rates for the three strategies](images/wins.svg)

Win odds comes out on top because it also looks at the other players. It takes risks when it is behind and plays safe when it is ahead.
