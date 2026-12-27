#include "../preview/ServeSample.h"

#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::cerr << __FILE__ << ':' << __LINE__ << ": check failed: " #expr << '\n'; \
        std::exit(EXIT_FAILURE); \
    } \
} while (false)

namespace {
using namespace restaurant;

bool clickable(const Board& view, Action action) {
    for (const Tile& t : view.tiles) {
        if (t.action == action)
            return view.hit(t.box.x + t.box.w / 2, t.box.y + t.box.h / 2) == action;
    }
    return false;
}

bool shows(const Board& view, const char* text) {
    for (const Tile& t : view.tiles)
        if (t.text.find(text) != std::string::npos) return true;
    return false;
}

void testMarkets() {
    RestaurantBoard board;
    const GameSession& game = board.session();
    CHECK(board.inMenu() && clickable(board.draw(), Action::Market));
    CHECK(board.draw().chefImage.w == 0 && board.draw(false, true).chefImage.w > 0);
    board.press(Action::Market);
    CHECK(board.levelNumber() == 1 && game.remainingSeconds() == 90);
    const Board live = board.draw(), preview = board.draw(true);
    CHECK(live.showKitchen && clickable(live, Action::Pause));
    CHECK(board.draw(false, true).chefImage.w == 0 && board.draw(true, true).chefImage.w > 0);
    for (const Tile& t : live.tiles) CHECK(t.action == Action::None || t.action == Action::Pause);
    for (Action a : {Action::ServeMeat, Action::ServeMixed, Action::ServeVegan,
                     Action::ServeRaw, Action::ServeBurnt, Action::SkipTen})
        CHECK(clickable(preview, a));
    serveSample(board, Action::ServeVegan);
    serveSample(board, Action::ServeMeat);
    CHECK(game.score() == 60 && game.bonusScore() == 0 && game.nextOrderIn() == 18);
    board.advance(18);
    serveSample(board, Action::ServeMixed);
    CHECK(board.advance(100) == 72 && game.score() == 105 && game.targetReached());
    const Board end = board.draw();
    CHECK(!end.showKitchen && shows(end, "完成 3 单") && shows(end, "超时 2 单") && shows(end, "未交 1 单"));

    board.press(Action::Menu);
    CHECK(board.inMenu() && clickable(board.draw(), Action::Night));
    board.press(Action::Night);
    CHECK(board.levelNumber() == 2 && game.remainingSeconds() == 100 && game.score() == 0);
    serveSample(board, Action::ServeMeat);
    CHECK(shows(board.draw(), "连单还剩 12 秒") && shows(board.draw(), "已完成 #1"));
    board.press(Action::SkipTen);
    board.press(Action::Pause);
    CHECK(clickable(board.draw(), Action::Resume) && board.advance(40) == 0);
    serveSample(board, Action::ServeMeat);
    CHECK(game.score() == 35 && game.comboRemaining() == 2);
    CHECK(board.draw(true, true).chefImage.w == 0);
    board.press(Action::Resume);
    CHECK(shows(board.draw(), "连单还剩 2 秒"));
    board.advance(1);
    serveSample(board, Action::ServeMeat);
    serveSample(board, Action::ServeMixed);
    CHECK(game.score() == 125 && game.bonusScore() == 10);
    board.advance(17);
    serveSample(board, Action::ServeVegan);
    CHECK(game.score() == 150 && game.bonusScore() == 10 && game.targetReached());
    board.advance(72);
    CHECK(game.state() == SessionState::Finished && shows(board.draw(), "奖励 10 分"));
    board.press(Action::Restart);
    CHECK(board.levelNumber() == 2 && game.remainingSeconds() == 100 && game.expiredCount() == 0);
    CHECK(game.score() == 0 && game.bonusScore() == 0 && game.comboRemaining() == 0);
}

void testInterruptedStreaks() {
    RestaurantBoard board;
    board.press(Action::Night);
    const GameSession& game = board.session();
    serveSample(board, Action::ServeMeat);
    serveSample(board, Action::ServeVegan);
    CHECK(game.comboRemaining() == 0 && game.score() == 35);
    CHECK(!shows(board.draw(), "连单还剩"));
    serveSample(board, Action::ServeMeat);
    board.advance(12);
    serveSample(board, Action::ServeMixed);
    CHECK(game.bonusScore() == 0 && game.score() == 115);

    board.press(Action::Restart);
    board.advance(20);
    serveSample(board, Action::ServeMixed);
    CHECK(game.comboRemaining() == 12);
    board.advance(8);
    CHECK(game.expiredCount() == 1 && game.comboRemaining() == 0);
    serveSample(board, Action::ServeMeat);
    CHECK(game.bonusScore() == 0 && game.score() == 80);
}

void testTicketCapacity() {
    for (Action level : {Action::Market, Action::Night}) {
        RestaurantBoard board;
        board.press(level);
        const GameSession& game = board.session();
        do {
            int active = 0;
            for (const Order& order : game.orders())
                if (order.status == OrderStatus::Active) ++active;
            CHECK(active <= 3);
            if (game.nextOrderIn() < 0) break;
            CHECK(board.advance(game.nextOrderIn()) > 0);
        } while (true);
        board.advance(100);
        CHECK(game.state() == SessionState::Finished && shows(board.draw(), "未达标"));
    }
}

void testFeedback() {
    RestaurantBoard board;
    board.press(Action::Market);
    serveSample(board, Action::ServeMixed);
    CHECK(shows(board.draw(), "交错菜"));
    serveSample(board, Action::ServeRaw);
    CHECK(shows(board.draw(), "食材或做法不对"));
    serveSample(board, Action::ServeBurnt);
    CHECK(shows(board.draw(), "烧焦了"));
    board.advance(24);
    CHECK(shows(board.draw(), "快到期了") && shows(board.draw(), "荤素夹馍"));
    board.advance(10);
    CHECK(shows(board.draw(), "1 单超时"));
    serveSample(board, Action::ServeVegan);
    CHECK(shows(board.draw(), "订单已超时") && board.session().score() == 0);
    board.advance(2);
    serveSample(board, Action::ServeVegan);
    CHECK(shows(board.draw(), "已完成 #4") && board.session().score() == 25);
    board.advance(32);
    CHECK(shows(board.draw(), "距打烊") && shows(board.draw(), "22 秒"));
    board.press(Action::Pause);
    board.press(Action::Restart);
    CHECK(board.session().score() == 0 && board.session().remainingSeconds() == 90);
}
} // namespace

int main() {
    testMarkets();
    testInterruptedStreaks();
    testTicketCapacity();
    testFeedback();
    std::cout << "Part C board checks passed\n";
}
