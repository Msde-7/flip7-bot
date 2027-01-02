# Flip 7 Bot

Four bots play the card game Flip 7 against each other, each with its own strategy. You can watch a game in the terminal or run thousands and see who wins.

## The game

The deck has as many copies of a card as its number, so there are twelve 12s, three 3s and so on, plus a single 0. High cards are worth more, but you are more likely to draw them twice. There is also one each of +2, +4, +6, +8, +10 and x2.

On your turn you take a card or stop. If you draw a number you already have, you bust and get 0 points for the round. Seven different numbers gives 15 extra points and ends the round for everyone. Once someone reaches 200 points, the highest total wins.

![One turn with a hand of 12, 9 and 4](images/turn.png)

There are also three of each action card.

| Card | What it does |
|---|---|
| Freeze | The player who gets it banks their points and is out of the round |
| Flip Three | The player who gets it has to take three cards |
| Second Chance | Saves you from one bust |

You choose who gets a Freeze or a Flip Three. All four bots play them on the rival with the most points.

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
threshold    184  ##############################++++++    2 5 flip3 7 10 12 stay
exact        130  #####################                   11 11 BUST
win odds     152  #########################               +4 10 6 6 BUST
monte carlo  178  #############################+          2nd +2 7 2 freeze

threshold wins
```

`#` is points in the bank and `+` is points from this round. `2nd` is a Second Chance.

Play 1,000 games and see who wins the most. This takes a little while because monte carlo is slow.

```
./flip7 1000
```

## Strategies

Every game has four players, one for each strategy. A player's rivals are the other three.

| Name | How it decides |
|---|---|
| threshold | Stops when its number cards add up to 25, unless it has a Second Chance |
| exact | Takes a card if that gives more points on average |
| win odds | Takes a card if that gives a better chance to win the game |
| monte carlo | Plays out the rest of the round 100 times each way and picks the better one |

![Four strategies looking at the same hand](images/strategies.png)

## Who wins

![Win rates for the four strategies](images/wins.png)

Win odds and monte carlo are about even. They both look at the other players, so they take risks when they are behind and play safe when they are ahead. Threshold and exact only look at their own cards.
