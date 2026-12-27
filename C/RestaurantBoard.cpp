#include "RestaurantBoard.h"

#include <algorithm>
#include <cmath>

namespace restaurant {
namespace {
using std::string;
using std::to_string;

const auto vegan = RecipeType::VeganRoujiamo;
const auto meat = RecipeType::AllMeatRoujiamo;
const auto mixed = RecipeType::MeatAndVegetableRoujiamo;

// Each row is {arrival, dish, patience, points}. At most three open tickets.
LevelConfig menuFor(int number) {
    if (number == 1) {
        return {90, 80, {
            {0, vegan, 34, 25}, {0, meat, 45, 35}, {18, mixed, 47, 45},
            {36, vegan, 38, 25}, {52, meat, 35, 35}, {68, mixed, 34, 45}
        }};
    }
    return {100, 140, {
        {0, meat, 28, 35}, {0, meat, 38, 35}, {10, mixed, 35, 45},
        {28, vegan, 26, 25}, {38, meat, 34, 35}, {46, vegan, 25, 25},
        {55, mixed, 35, 45}, {72, meat, 30, 35}, {84, mixed, 24, 45}
    }};
}

string levelName(int number) { return number == 1 ? "早市小铺" : "夜市快档"; }

string dishName(RecipeType recipe) {
    if (recipe == vegan) return "素食夹馍";
    if (recipe == meat) return "全肉夹馍";
    return "荤素夹馍";
}

string seconds(double time) {
    return to_string(static_cast<int>(std::ceil(time - kClockTolerance))) + " 秒";
}

string clockText(double time) {
    const int n = static_cast<int>(std::ceil(time - kClockTolerance));
    return to_string(n / 60) + (n % 60 < 10 ? ":0" : ":") + to_string(n % 60);
}

constexpr unsigned ink = 0x253E38, leaf = 0x17715D, chili = 0xC7452C;
constexpr unsigned cream = 0xFFF3D8, paper = 0xFFFCF3, honey = 0xFFCA63;
constexpr unsigned muted = 0x586D64, mint = 0xDDF1DC;

void fill(Board& b, Box box, unsigned color, float r = 0, Action act = Action::None) {
    b.tiles.push_back({box, color, r, "", 0, act});
}

void label(Board& b, Box box, const string& s, float size, unsigned color = ink) {
    if (!s.empty()) b.tiles.push_back({box, color, 0, s, size, Action::None});
}

void button(Board& b, Box box, Action action, const string& text, unsigned color,
            unsigned textColor = paper, float size = 21) {
    fill(b, box, color, 12, action);
    label(b, {box.x+6, box.y, box.w-12, box.h}, text, size, textColor);
}

// Small menu illustration built from the same primitives as the ticket panels.
void bun(Board& b, float x, float y, float s, RecipeType recipe) {
    auto part = [&](float left, float top, float w, float h, float r, unsigned c) {
        fill(b, {x+left*s, y+top*s, w*s, h*s}, c, r*s);
    };
    part(3, 36, 58, 15, 7, 0xB15D2C);
    part(3, 34, 58, 13, 6, honey);
    if (recipe != vegan) part(1, 27, 62, 12, 6, 0x8F3E2F);
    if (recipe != meat) {
        part(0, 24, 64, 10, 5, 0x519749);
        for (int i = 0; i < 3; ++i) part(6+i*18, 26, 13, 11, 5, 0x519749);
    }
    part(3, 4, 58, 25, 12, 0xE49038);
    part(3, 2, 58, 22, 11, honey);
    for (int i = 0; i < 3; ++i) part(15+i*14, i == 1 ? 7 : 11, 6, 3, 1, paper);
}

void storefront(Board& b) {
    fill(b, {0, 0, 1280, 720}, cream);
    for (int i = 0; i < 16; ++i) {
        const unsigned c = i%2 == 0 ? chili : paper;
        fill(b, {i*80.f, 5, 80, 60}, c, 28);
        fill(b, {i*80.f, 0, 80, 35}, c);
    }
}

void levelMenu(Board& b, bool preview, bool hasChefImage) {
    storefront(b);
    if (hasChefImage) {
        b.chefImage = {448, 83, 96, 96};
    } else {
        bun(b, 456, 95, 1.35f, mixed);
    }
    label(b, {563, 85, 260, 86}, "限时餐厅", 60);
    label(b, {180, 177, 920, 40}, "选一个摊位，开门营业", 24, muted);
    for (int i = 0; i < 2; ++i) {
        const float x = 120.f + i*540;
        const unsigned color = i == 0 ? leaf : chili;
        const auto level = menuFor(i+1);
        fill(b, {x, 253, 500, 354}, 0xE7CCA1, 26);
        fill(b, {x, 245, 500, 354}, paper, 26);
        fill(b, {x+32, 277, 60, 42}, color, 12);
        label(b, {x+32, 277, 60, 42}, i == 0 ? "01" : "02", 24, paper);
        label(b, {x+109, 272, 160, 52}, levelName(i+1), 35);
        bun(b, x+381, 272, 1.2f, i == 0 ? vegan : meat);
        fill(b, {x+32, 349, 436, 2}, 0xEBDCC6);
        label(b, {x+26, 363, 448, 55}, seconds(level.timeLimitSeconds) + "     /     目标 " +
              to_string(level.targetScore) + " 分", 30, color);
        label(b, {x+22, 424, 456, 36}, i == 0 ? "先做一份素食夹馍，熟悉出餐流程" :
              "12 秒内连续交对，后续每单多得 5 分", 21);
        button(b, {x+32, 488, 436, 76}, i == 0 ? Action::Market : Action::Night,
               i == 0 ? "开始营业" : "挑战夜市", color, paper, 26);
    }
    label(b, {100, 640, 1080, 42}, preview ?
          "订单试玩版　·　点击菜名模拟交单，厨房背景暂时不能操作" :
          "从取料区拿食材，按订单加工装盘，再送到绿色出餐口", 20, muted);
}

void ticket(Board& b, const Order& order, float y, double levelTime) {
    const bool closing = levelTime < order.remainingSeconds - kClockTolerance;
    const double left = std::min(order.remainingSeconds, levelTime);
    const bool rush = left <= 10 + kClockTolerance;
    const unsigned accent = rush ? chili : leaf;
    fill(b, {978, y, 284, 166}, paper, 16);
    fill(b, {992, y+14, 54, 34}, ink, 9);
    label(b, {992, y+14, 54, 34}, "#" + to_string(order.id), 19, paper);
    label(b, {1052, y+10, 118, 42}, dishName(order.recipe), 25);
    label(b, {1170, y+14, 79, 34}, "+" + to_string(order.points) + " 分", 19, leaf);
    label(b, {988, y+56, 264, 26}, order.recipe == meat ? "肉切好后加热，再配面包" :
          order.recipe == vegan ? "生菜切好，配面包" : "肉切好后加热，生菜切好", 18);
    label(b, {988, y+81, 264, 26}, order.recipe == mixed ? "加面包，一起装盘" :
          "一起装盘", 18);
    label(b, {990, y+110, 260, 30}, (closing ? "距打烊  " : rush ? "快到期了  " : "还剩  ") +
          seconds(left), 18, accent);
    fill(b, {997, y+144, 246, 8}, 0xE9E5D7, 4);
    const float w = static_cast<float>(246 * left / order.durationSeconds);
    fill(b, {997, y+144, w, 8}, accent, std::min(4.f, w/2));
}

void sampleButtons(Board& b) {
    fill(b, {68, 270, 824, 180}, ink, 24);
    label(b, {86, 285, 788, 42}, "模拟交单　·　点一道菜，看看能得几分", 23, paper);
    button(b, {89, 343, 146, 54}, Action::ServeVegan, "素食夹馍", mint, ink);
    button(b, {245, 343, 146, 54}, Action::ServeMeat, "全肉夹馍", honey, ink);
    button(b, {401, 343, 146, 54}, Action::ServeMixed, "荤素夹馍", honey, ink);
    button(b, {557, 343, 146, 54}, Action::ServeRaw, "交生肉", cream, chili);
    button(b, {713, 343, 158, 54}, Action::ServeBurnt, "交烧焦的肉", cream, chili);
    label(b, {95, 406, 770, 32}, "右侧是待做的订单。试试交错菜，或快进到订单超时。", 17, mint);
}

void summary(Board& b, const GameSession& game, int number) {
    storefront(b);
    const bool paused = game.state() == SessionState::Paused;
    const bool won = game.targetReached();
    const auto& list = game.orders();
    const auto done = std::count_if(list.begin(), list.end(), [](const Order& o) {
        return o.status == OrderStatus::Completed;
    });
    const auto pending = list.size() - done - game.expiredCount();
    const unsigned accent = paused || won ? leaf : chili;
    fill(b, {236, 118, 808, 518}, 0xE7CCA1, 26);
    fill(b, {236, 110, 808, 518}, paper, 26);
    label(b, {272, 148, 736, 32}, levelName(number) + (paused ? "   /   还剩 " +
          clockText(game.remainingSeconds()) : "   /   本局结算"), 23, muted);
    label(b, {272, 194, 736, 78}, paused ? "已暂停" : won ? "达标啦！" : "未达标", 52, accent);
    label(b, {272, 284, 736, 58}, "得分 " + to_string(game.score()) +
          "    /    目标 " + to_string(game.targetScore()), 32);
    label(b, {260, 366, 760, 44}, "完成 " + to_string(done) + " 单     超时 " +
          to_string(game.expiredCount()) + " 单     " + (paused ? "待做 " : "未交 ") +
          to_string(pending) + " 单", 25);
    label(b, {268, 422, 744, 45}, paused ? "暂时停止计时，继续后从这里接着玩" :
          number == 2 ? "总分已含连续出餐奖励 " + to_string(game.bonusScore()) + " 分" :
          won ? "可以去夜市挑战连续出餐了" : "先把生菜切好，再和面包一起装盘", 20, muted);
    if (paused) {
        button(b, {292, 500, 216, 72}, Action::Resume, "继续营业", leaf, paper, 24);
        button(b, {532, 500, 216, 72}, Action::Restart, "重新开始", honey, ink, 24);
    } else {
        button(b, {292, 500, 456, 72}, Action::Restart, "再来一局", leaf, paper, 24);
    }
    button(b, {772, 500, 216, 72}, Action::Menu, "返回选关", ink, paper, 24);
}
}  // namespace

Action Board::hit(float x, float y) const {
    for (auto it = tiles.rbegin(); it != tiles.rend(); ++it) {
        if (it->action != Action::None && it->box.contains(x, y)) return it->action;
    }
    return Action::None;
}

RestaurantBoard::RestaurantBoard() : session_(menuFor(1)) {}

void RestaurantBoard::press(Action action) {
    if (inMenu_) {
        if (action != Action::Market && action != Action::Night) return;
        level_ = action == Action::Market ? 1 : 2;
        session_ = GameSession(menuFor(level_), level_ == 2);
        inMenu_ = false;
    } else if (action == Action::Pause) {
        session_.pause();
        return;
    } else if (action == Action::Resume) {
        session_.resume();
        return;
    } else if (action == Action::SkipTen) {
        advance(10);
        return;
    } else if (action == Action::Menu) {
        session_ = GameSession(menuFor(1));
        inMenu_ = true;
        return;
    } else if (action != Action::Restart) {
        return;
    }
    feedbackTime_ = 0;
    session_.restart();
}

double RestaurantBoard::advance(double seconds) {
    const auto before = session_.expiredCount();
    const double dt = session_.advance(seconds);
    feedbackTime_ = std::max(0.0, feedbackTime_ - dt);
    if (session_.expiredCount() != before) {
        feedback_ = to_string(session_.expiredCount() - before) + " 单超时，未加分";
        feedbackTime_ = 3;
        success_ = false;
    }
    return dt;
}

DeliveryResult RestaurantBoard::deliver(const Plate& plate) {
    const auto result = session_.deliver(plate);
    switch (result.status) {
        case DeliveryStatus::Accepted:
            feedback_ = "已完成 #" + to_string(result.orderId) + "　+" + to_string(result.points) + " 分";
            if (result.bonus) feedback_ += "（含连单奖励 5 分）";
            break;
        case DeliveryStatus::Burnt: feedback_ = "肉烧焦了，不能得分。换一份再试"; break;
        case DeliveryStatus::InvalidDish: feedback_ = "食材或做法不对，请检查餐盘和加工状态"; break;
        case DeliveryStatus::NoMatchingOrder: feedback_ = "交错菜了，当前没有这道菜的订单"; break;
        case DeliveryStatus::OrderExpired: feedback_ = "这道菜的订单已超时，未加分"; break;
        case DeliveryStatus::NotPlaying: return result;
    }
    success_ = result.status == DeliveryStatus::Accepted;
    feedbackTime_ = 3;
    return result;
}

Board RestaurantBoard::draw(bool preview, bool hasChefImage) const {
    Board b;
    if (inMenu_) {
        levelMenu(b, preview, hasChefImage);
        return b;
    }
    if (session_.state() != SessionState::Playing) {
        summary(b, session_, level_);
        return b;
    }
    b.showKitchen = true;
    fill(b, {0, 0, 1280, 90}, ink);
    bun(b, 24, 18, 1, mixed);
    label(b, {94, 16, 144, 58}, levelName(level_), 30, paper);
    label(b, {264, 14, 200, 62}, "剩余  " + clockText(session_.remainingSeconds()), 29,
          session_.remainingSeconds() <= 10 ? honey : paper);
    label(b, {476, 14, 304, 62}, "得分 " + to_string(session_.score()) + " / " +
          to_string(session_.targetScore()), 30, honey);
    button(b, {824, 18, 116, 54}, Action::Pause, "暂停", cream, ink);
    fill(b, {960, 90, 320, 630}, 0xE9D7B6);
    int count = 0;
    for (const Order& order : session_.orders()) {
        if (order.status == OrderStatus::Active) {
            ticket(b, order, 106.f + 179*count++, session_.remainingSeconds());
        }
    }
    label(b, {976, 15, 288, 60}, "待做订单   " + to_string(count), 27, paper);
    if (!count) label(b, {976, 295, 288, 70}, session_.nextOrderIn() >= 0 ?
          "当前订单已清空" : "没有新订单了", 23);
    const double comboTime = session_.comboRemaining();
    if (comboTime > 0) {
        fill(b, {976, 641, 288, 32}, mint, 8);
        label(b, {983, 641, 274, 32}, "连单还剩 " + seconds(comboTime) + " · 下一单 +5 分", 18, leaf);
    }
    label(b, {970, comboTime > 0 ? 676.f : 650.f, 300, 40}, session_.nextOrderIn() >= 0 ?
          "下一单还有 " + seconds(session_.nextOrderIn()) : "本局订单已全部发出", 19);
    fill(b, {0, 630, 960, 90}, cream);
    const string tip = level_ == 1 ? "相同菜品先交最早的一单。肉切好后加热 3 秒，满 5 秒会烧焦。" :
        "12 秒内连续交对，每单多得 5 分。交错或超时会中断。";
    label(b, {18, 642, preview ? 748.f : 924.f, 66}, feedbackTime_ > 0 ? feedback_ : tip,
          feedbackTime_ > 0 ? 25 : 21, feedbackTime_ > 0 ? (success_ ? leaf : chili) : ink);
    if (preview) {
        if (hasChefImage) b.chefImage = {408, 450, 96, 96};
        sampleButtons(b);
        button(b, {778, 648, 162, 54}, Action::SkipTen, "快进 10 秒", ink);
    }
    return b;
}
}  // namespace restaurant
