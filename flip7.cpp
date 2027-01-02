#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <print>
#include <random>
#include <string>
#include <thread>
#include <vector>

// how many of each card are left. 0 to 12 (corresponding to their point values), then +2 to +10, then x2,
// then the action cards
using Deck = std::array<int, 22>;

const Deck full_deck{1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 1, 1, 1, 1, 1, 1, 3, 3, 3};
const Deck empty_deck{};

// where these are in the deck
const int x2 = 18;
const int freeze = 19;
const int flip_three = 20;
const int second_chance = 21;

std::mt19937 rng{std::random_device{}()};

bool is_number(int card) { return card <= 12; }
bool is_plus(int card) { return card > 12 && card < x2; }
int plus_value(int card) { return 2 * (card - 12); }  // card 13 is +2, card 14 is +4 and so on

std::string card_name(int card) {
    if (is_number(card)) return std::to_string(card);
    if (is_plus(card)) return "+" + std::to_string(plus_value(card));
    if (card == x2) return "x2";
    if (card == freeze) return "freeze";
    if (card == flip_three) return "flip3";
    return "2nd";
}

struct Game;
struct Player;
// a strategy looks at the game and says yes or no to another card
using Strategy = bool (*)(const Game&, const Player&);

struct Player {
    std::string name;
    Strategy wants_card;
    int total = 0;
    std::vector<int> cards{};
    bool active = true;
    bool bust = false;

    bool has(int card) const { return std::ranges::contains(cards, card); }

    // true if it used up a second chance
    bool add(int card) {
        if (is_number(card) && has(card)) {
            if (has(second_chance)) {
                std::erase(cards, second_chance);
                return true;
            }
            bust = true;
            active = false;
        }
        cards.push_back(card);  // add it even on a bust so it gets discarded later
        return false;
    }

    bool has_seven() const {
        return !bust && std::ranges::count_if(cards, is_number) == 7;
    }

    int number_sum() const {
        int sum = 0;
        for (int card : cards) {
            if (is_number(card)) sum += card;
        }
        return sum;
    }

    int score() const {
        if (bust) return 0;
        int points = number_sum();
        if (has(x2)) points *= 2;  // only doubles the numbers
        for (int card : cards) {
            if (is_plus(card)) points += plus_value(card);
        }
        if (has_seven()) points += 15;
        return points;
    }
};

struct Game {
    std::vector<Player> players;
    bool watch = false;
    Deck deck = full_deck;
    Deck discard = empty_deck;
    int turn = 0;

    int draw() {
        // more copies left means more likely to be picked
        std::discrete_distribution<int> pick(deck.begin(), deck.end());
        int card = pick(rng);
        --deck[card];
        if (deck == empty_deck) std::swap(deck, discard);  // ran out, so reuse the discards
        return card;
    }

    bool round_over() const {
        bool anyone_active = false;
        for (const Player& p : players) {
            if (p.has_seven()) return true;
            if (p.active) anyone_active = true;
        }
        return !anyone_active;
    }

    // action cards go to the rival with the most points, or to ourselves if everyone else is done
    Player& pick_target(Player& me) {
        Player* target = &me;
        int most = -1;
        for (Player& p : players) {
            if (p.name == me.name || !p.active) continue;
            if (p.total + p.score() > most) {
                most = p.total + p.score();
                target = &p;
            }
        }
        return *target;
    }

    // you can only hold one second chance, so an extra one goes to whoever is furthest behind
    void give_away_chance(const Player& me) {
        Player* target = nullptr;
        for (Player& p : players) {
            if (p.name == me.name || !p.active || p.has(second_chance)) continue;
            if (!target || p.total + p.score() < target->total + target->score()) target = &p;
        }
        if (target) target->add(second_chance);
        else ++discard[second_chance];
    }

    void take_card(Player& p) { use_card(p, draw()); }

    void use_card(Player& p, int card) {
        if (card == freeze) {
            Player& target = pick_target(p);
            target.add(card);
            target.active = false;  // keeps the points but is out of the round
        } else if (card == flip_three) {
            Player& target = pick_target(p);
            target.add(card);
            take_three(target);
        } else if (card == second_chance && p.has(second_chance)) {
            give_away_chance(p);
        } else if (p.add(card)) {
            ++discard[card];
            ++discard[second_chance];
        }
    }

    void take_three(Player& p) {
        std::vector<int> later;
        for (int i = 0; i < 3 && p.active && !p.has_seven(); ++i) {
            int card = draw();
            // the rules say these wait until all three cards are out
            if (card == freeze || card == flip_three) later.push_back(card);
            else use_card(p, card);
        }
        for (int card : later) {
            if (p.active && !round_over()) use_card(p, card);
            else ++discard[card];
        }
    }

    void play_round(int first) {
        for (Player& p : players) {
            p.cards.clear();
            p.active = true;
            p.bust = false;
        }

        // one card each, but an action card can already knock someone out here
        for (int i = 0; i < std::ssize(players); ++i) {
            Player& p = players[(first + i) % players.size()];
            if (p.active && !round_over()) take_card(p);
        }

        turn = first;
        finish_round();

        for (Player& p : players) {
            p.total += p.score();
            for (int card : p.cards) ++discard[card];
        }
    }

    // also used by monte carlo to finish a round that already started
    void finish_round() {
        while (!round_over()) {
            Player& p = players[turn % players.size()];
            ++turn;
            if (!p.active) continue;  // already stopped or bust

            // you can't stop with no cards
            if (p.cards.empty() || p.wants_card(*this, p)) {
                take_card(p);
            } else {
                p.active = false;
            }
            if (watch) show();
        }
        for (Player& p : players) p.active = false;  // someone with seven stops everyone
    }

    // keep playing rounds until someone has 200 and is not tied
    std::string play() {
        int first = rng() % players.size();
        while (true) {
            play_round(first);
            ++first;  // next player starts the next round

            int best = 0;
            bool tie = false;
            std::string winner;
            for (const Player& p : players) {
                if (p.total > best) {
                    best = p.total;
                    winner = p.name;
                    tie = false;
                } else if (p.total == best) {
                    tie = true;
                }
            }
            if (best >= 200 && !tie) return winner;
        }
    }

    // one row per player. # is banked, + is still at risk
    void show() const {
        std::print("\x1b[H\x1b[J");  // clears the screen
        for (const Player& p : players) {
            std::string bar(p.total / 6, '#');
            bar += std::string(p.score() / 6, '+');

            std::string hand;
            for (int card : p.cards) hand += card_name(card) + " ";
            if (p.bust) hand += "BUST";
            else if (!p.active && !p.has(freeze)) hand += "stay";

            std::println("{:<12}{:>4}  {:<40}{}", p.name, p.total, bar, hand);
        }
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
};

// just stop at 25, no thinking about the deck. with a second chance the next card is free
bool threshold(const Game&, const Player& me) {
    return me.has(second_chance) || me.number_sum() < 25;
}

// two ways to say how good a hand is
using Value = double (*)(const Game&, const Player&);

double points(const Game&, const Player& me) {
    return me.score();
}

double win_chance(const Game& game, const Player& me) {
    int mine = me.total + me.score();
    std::vector<int> rivals;
    for (const Player& p : game.players) {
        if (p.name == me.name) continue;
        int score = p.score();
        // still playing, so guess they get at least 20
        if (p.active) score = std::max(score, 20);
        rivals.push_back(p.total + score);
    }

    // close to the end even a small lead matters
    bool near_end = mine >= 200 || std::ranges::max(rivals) >= 200;
    double scale = near_end ? 5 : 30;

    // 1 if we are way ahead, close to 0 if we are way behind
    double sum = 1;
    for (int rival : rivals) sum += std::exp((rival - mine) / scale);
    return 1 / sum;
}

// average value of the hand after one more card. action cards just count as no points
double after_hit(const Game& game, const Player& me, Value value) {
    double sum = 0;
    int left = 0;
    for (int card = 0; card < std::ssize(game.deck); ++card) {
        if (game.deck[card] == 0) continue;
        // pretend we drew it and see how good the hand is
        Player next = me;
        next.add(card);
        sum += game.deck[card] * value(game, next);
        left += game.deck[card];
    }
    return sum / left;
}

// take a card if it gives more points on average
bool exact(const Game& game, const Player& me) {
    return after_hit(game, me, points) > points(game, me);
}

// same thing but with the chance to win, so it takes risks when behind
bool win_odds(const Game& game, const Player& me) {
    return after_hit(game, me, win_chance) > win_chance(game, me);
}

// finish the round 100 times and average our chance to win
double simulate(const Game& game, const Player& me, bool hit) {
    const int tries = 100;
    double sum = 0;
    for (int i = 0; i < tries; ++i) {
        Game copy = game;
        copy.watch = false;
        for (Player& p : copy.players) {
            p.wants_card = threshold;  // fast and good enough for a guess
            if (p.name != me.name) continue;
            if (hit) copy.take_card(p);
            else p.active = false;
        }
        copy.finish_round();
        for (const Player& p : copy.players) {
            if (p.name == me.name) sum += win_chance(copy, p);
        }
    }
    return sum / tries;
}

// no math for what the rivals might do, just try it out both ways
bool monte_carlo(const Game& game, const Player& me) {
    return simulate(game, me, true) > simulate(game, me, false);
}

int main(int argc, char** argv) {
    const std::vector<Player> players{
        {"threshold", threshold}, {"exact", exact}, {"win odds", win_odds}, {"monte carlo", monte_carlo}};

    // no number given, so just show one game
    if (argc < 2) {
        Game game{players, true};
        std::string winner = game.play();
        std::println("\n{} wins", winner);
        return 0;
    }

    int games = std::stoi(argv[1]);
    std::map<std::string, int> wins;
    for (int i = 0; i < games; ++i) {
        Game game{players};
        ++wins[game.play()];
    }
    for (const Player& p : players) {
        double percent = 100.0 * wins[p.name] / games;
        std::println("{:<12} {:4.1f}%", p.name, percent);
    }
}
