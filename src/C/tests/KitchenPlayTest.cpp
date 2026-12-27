#include "../KitchenPlay.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "Check failed at line " << __LINE__ << ": " #expr "\n"; \
    std::exit(1); \
} } while (false)

namespace {
using namespace restaurant;
using kitchen::KitchenSession;
using kitchen::Vec;

void tap(KitchenPlay& play, PlayKey key) {
    play.key(key, true);
    play.key(key, false);
}

void axis(KitchenPlay& play, float target, bool horizontal) {
    const auto position = [&] {
        const auto point = play.kitchen()->player.position;
        return horizontal ? point.x : point.y;
    };
    const bool increasing = target > position();
    const bool screenRight = increasing != (play.board().levelNumber() == 2);
    const auto key = horizontal ? (screenRight ? PlayKey::Right : PlayKey::Left) :
                                  (increasing ? PlayKey::Up : PlayKey::Down);
    play.key(key, true);
    for (int i = 0; i < 2000 && std::abs(target - position()) > 2; ++i) {
        const float before = position();
        play.advance(1.0/180);
        CHECK(position() != before);
    }
    play.key(key, false);
    CHECK(std::abs(target - position()) <= 2);
}

void go(KitchenPlay& play, Vec point) {
    const auto position = play.kitchen()->player.position;
    if ((position.x < 400) != (point.x < 400)) axis(play, 115, false);
    axis(play, point.x, true);
    axis(play, point.y, false);
}

void station(KitchenPlay& play, int index) {
    go(play, KitchenSession::point(index));
    tap(play, PlayKey::Use);
}

void makeMeat(KitchenPlay& play, bool testPause) {
    station(play, 5); // Get empty plate.
    station(play, 6); // Put it on the assembly counter.
    station(play, 0); // Get meat.
    station(play, 4); // Raw meat is rejected here.
    CHECK(play.kitchen()->player.ingredient() && play.kitchen()->oven.item == nullptr);
    station(play, 3);
    station(play, 4);
    CHECK(play.kitchen()->oven.item && play.kitchen()->player.empty());

    play.advance(2);
    if (testPause) {
        const auto remaining = play.board().session().remainingSeconds();
        play.key(PlayKey::Right, true);
        play.key(PlayKey::Pause, true);
        play.key(PlayKey::Pause, true); // Auto-repeat cannot resume.
        play.advance(10);
        CHECK(play.board().session().state() == SessionState::Paused);
        CHECK(play.board().session().remainingSeconds() == remaining);
        CHECK(play.kitchen()->oven.station.getCookingTime() == 2);
        play.key(PlayKey::Pause, false);
        tap(play, PlayKey::Pause);
        const auto before = play.kitchen()->player.position;
        play.advance(.5);
        const auto after = play.kitchen()->player.position;
        CHECK(before.x == after.x && before.y == after.y);
        play.advance(.5);
    } else {
        play.advance(1);
    }
    tap(play, PlayKey::Use); // Take cooked meat from oven.
    CHECK(play.kitchen()->player.ingredient() && play.kitchen()->player.ingredient()->isCooked());
    station(play, 6);
    station(play, 2);
    station(play, 6);
    tap(play, PlayKey::Use); // Pick up the completed plate.
    CHECK(play.kitchen()->player.plate()->getIngredientCount() == 2);
    go(play, {820, 170});
    tap(play, PlayKey::Use);
    CHECK(play.kitchen()->player.empty());
}

void testAnimationAndRestart() {
    KitchenPlay play;
    CHECK(play.draw(true).chefImage.w > 0);
    play.press(Action::Market);
    const float start = play.draw(true).chefImage.x;
    play.key(PlayKey::Right, true);
    play.advance(.12);
    auto walking = play.draw(true);
    CHECK(walking.chefImage.x > start && walking.chefRow == 2 && walking.chefColumn >= 2);
    play.key(PlayKey::Right, false);
    play.advance(.1);
    CHECK(play.draw(true).chefColumn < 2);
    go(play, {355, 300});
    play.key(PlayKey::Right, true);
    for (int i = 0; i < 120; ++i) play.advance(1.0/120);
    play.key(PlayKey::Right, false);
    CHECK(play.kitchen()->player.position.x <= 384);
    station(play, 5);
    CHECK(play.kitchen()->player.plate());
    play.press(Action::Pause);
    play.press(Action::Restart);
    CHECK(play.kitchen()->player.empty() && play.board().session().remainingSeconds() == 90);
    CHECK(!play.kitchen()->counter.isOccupied() && !play.kitchen()->oven.item);
    play.press(Action::Menu);
    CHECK(play.kitchen() == nullptr);
}

void testDelivery() {
    KitchenPlay play;
    play.press(Action::Night);
    CHECK(play.kitchen()->world.walls.size() == 3);
    const float start = play.draw(true).chefImage.x;
    play.key(PlayKey::Left, true);
    play.advance(.1);
    play.key(PlayKey::Left, false);
    CHECK(play.draw(true).chefImage.x < start && play.draw(true).chefRow == 1);
    station(play, 5);
    go(play, {820, 170});
    tap(play, PlayKey::Use);
    CHECK(play.kitchen()->player.plate() && play.board().session().score() == 0);
    play.press(Action::Restart);
    makeMeat(play, true);
    CHECK(play.board().session().score() == 35);
    makeMeat(play, false);
    CHECK(play.board().session().score() == 75 && play.board().session().bonusScore() == 5);
    tap(play, PlayKey::Use);
    CHECK(play.board().session().score() == 75);
    CHECK(play.board().session().orders()[1].status == OrderStatus::Completed);
    play.advance(150);
    CHECK(play.board().session().state() == SessionState::Finished);
}
}

int main() {
    testAnimationAndRestart();
    testDelivery();
    std::cout << "Keyboard play checks passed\n";
}
