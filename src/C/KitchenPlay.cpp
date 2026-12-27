#include "KitchenPlay.h"

#include <algorithm>
#include <cmath>

namespace restaurant {
namespace {
using kitchen::Vec;
constexpr unsigned paper = 0xFFFCF3;
constexpr unsigned ink = 0x253E38;
constexpr unsigned moss = 0x17715D;
const Vec exitPoint{820, 170};

float distanceSquared(Vec first, Vec second) {
    const float dx = first.x - second.x;
    const float dy = first.y - second.y;
    return dx*dx + dy*dy;
}

const char* hand(const kitchen::Player& player) {
    if (const auto* plate = player.plate()) {
        return plate->isEmpty() ? "空餐盘" : "已装菜的餐盘";
    }
    const auto* ingredient = player.ingredient();
    if (!ingredient) return "空手";
    switch (ingredient->getType()) {
    case IngredientType::Meat:
        if (ingredient->isBurnt()) return "烧焦的肉";
        if (ingredient->isCooked()) return "熟肉";
        return ingredient->isChopped() ? "切好的肉" : "生肉";
    case IngredientType::Lettuce:
        return ingredient->isChopped() ? "切好的生菜" : "生菜";
    case IngredientType::Bread: return "面包";
    }
    return "食材";
}

const char* feedback(const std::string& message) {
    if (message == "OK") return "操作成功";
    if (message == "Move closer") return "靠近一个工位再按 F";
    if (message == "Hands full") return "手里已有物品，先装盘或丢弃";
    if (message == "Cannot chop") return "拿生肉或生菜到砧板切配";
    if (message == "Cannot cook") return "拿切好的肉到炉灶加热";
    if (message == "Cannot take food") return "炉灶里没有食材";
    if (message == "No plate" || message == "Cannot plate food") return "先把餐盘放在装盘台上";
    if (message == "Cannot place plate") return "装盘台已经有餐盘";
    if (message == "Oven busy") return "炉灶正被占用";
    if (message == "Cannot discard") return "手里没有可丢弃的物品";
    return "请检查手持物品与工位";
}
}

bool KitchenPlay::playing() const {
    return board_.session().state() == SessionState::Playing && kitchen_ != nullptr;
}

float KitchenPlay::orientation() const {
    return board_.levelNumber() == 2 ? -1.f : 1.f;
}

void KitchenPlay::clearInput() {
    keys_.fill(false);
    walking_ = false;
}

void KitchenPlay::press(Action action) {
    if (action == Action::None || action >= Action::ServeVegan) return;
    board_.press(action);
    clearInput();
    if (board_.inMenu()) {
        kitchen_.reset();
    } else if (action == Action::Market || action == Action::Night || action == Action::Restart) {
        kitchen_.reset(new kitchen::KitchenSession);
        kitchen_->player.speed = 510;
        if (board_.levelNumber() == 2) {
            kitchen_->world.walls.push_back({220, 490, 170, 42});
            kitchen_->world.walls.push_back({635, 418, 145, 42});
        }
        facing_ = 0;
        animationTime_ = 0;
        notice_ = "先领餐盘，放到装盘台，再准备食材";
    }
}

void KitchenPlay::key(PlayKey key, bool down) {
    const auto index = static_cast<std::size_t>(key);
    if (!down) {
        keys_[index] = false;
        return;
    }
    if (key == PlayKey::Pause) {
        if (keys_[index]) return;
        if (playing()) press(Action::Pause);
        else if (board_.session().state() == SessionState::Paused) press(Action::Resume);
        keys_[index] = true;
        return;
    }
    if (!playing() || keys_[index]) return;
    keys_[index] = true;
    if (key == PlayKey::Use) use();
}

void KitchenPlay::advance(double seconds) {
    if (!playing()) return;
    const float step = static_cast<float>(board_.advance(seconds));
    if (step <= 0) return;
    const Vec input{static_cast<float>(keys_[1]) - keys_[0],
                    static_cast<float>(keys_[2]) - keys_[3]};
    const Vec before = kitchen_->player.position;
    kitchen_->step({input.x * orientation(), input.y}, {}, step);
    const bool moved = distanceSquared(before, kitchen_->player.position) > 0.00001f;
    if (input.x || input.y) {
        facing_ = std::abs(input.x) > std::abs(input.y) ? (input.x > 0 ? 2 : 1) :
                  (input.y > 0 ? 3 : 0);
    }
    if (walking_ != moved) animationTime_ = 0;
    walking_ = moved;
    animationTime_ = std::fmod(animationTime_ + step, 1.0);
    if (!playing()) clearInput();
}

void KitchenPlay::use() {
    auto& player = kitchen_->player;
    const float toExit = distanceSquared(player.position, exitPoint);
    float nearest = player.reach * player.reach;
    int station = -1;
    for (int index = 0; index < 8; ++index) {
        const auto point = kitchen::KitchenSession::point(index);
        const float distance = distanceSquared(player.position, point);
        if (distance <= nearest) {
            nearest = distance;
            station = index;
        }
    }
    if (toExit <= nearest) {
        auto* plate = player.plate();
        if (!plate) {
            notice_ = "拿起装好的餐盘，靠近出餐口再按 F";
            return;
        }
        const auto result = board_.deliver(*plate);
        if (result.status == DeliveryStatus::Accepted) {
            player.discard(exitPoint);
            notice_ = "交单成功，去取新餐盘";
        } else {
            notice_ = "餐盘仍在手中，查看底部出餐结果";
        }
        return;
    }
    if (station == 4 && player.ingredient() && player.ingredient()->getType() == IngredientType::Meat &&
        !player.ingredient()->isChopped()) {
        notice_ = "肉要先在砧板切好，再放入炉灶";
        return;
    }
    kitchen_->use(player);
    notice_ = feedback(player.feedback);
}

Board KitchenPlay::draw(bool hasBaker) const {
    Board view = board_.draw(false, hasBaker);
    if (!view.showKitchen || !kitchen_) return view;

    std::vector<Tile> floor;
    auto fill = [&](Box b, unsigned color, float radius = 0) {
        floor.push_back({b, color, radius, "", 0, Action::None});
    };
    auto label = [&](Box b, const std::string& text, float size, unsigned color = ink) {
        floor.push_back({b, color, 0, text, size, Action::None});
    };
    auto x = [&](float v) { return 480 + orientation() * (v - 480) * .8f; };
    auto y = [](float v) { return 610 - v * .8f; };
    fill({0, 90, 960, 540}, 0xF3D3AA);
    fill({76, 98, 808, 512}, 0xFFEDD1, 18);
    for (int row = 0; row < 16; ++row) {
        for (int col = 0; col < 24; ++col) {
            if ((row + col) % 2 == 0) fill({96.f+col*32, 98.f+row*32, 32, 32}, 0xF9E5C2);
        }
    }
    for (const auto& wall : kitchen_->world.walls) {
        fill({std::min(x(wall.x), x(wall.x + wall.w)), y(wall.y + wall.h),
              wall.w * .8f, wall.h * .8f}, 0xB77657, 7);
    }
    const char* stations[] = {"取肉", "取生菜", "取面包", "砧板", "炉灶", "领盘", "装盘", "垃圾桶", "出餐口"};
    const auto& player = kitchen_->player;
    for (int i = 0; i < 9; ++i) {
        const auto point = i == 8 ? exitPoint : kitchen::KitchenSession::point(i);
        const float px = x(point.x), py = y(point.y);
        const bool near = distanceSquared(point, player.position) <= player.reach * player.reach;
        if (near) fill({px-35, py-36, 70, 57}, 0xFFCC62, 13);
        fill({px-31, py-32, 62, 49}, i == 8 ? moss : 0x794937, 9);
        label({px-30, py-29, 60, 42}, stations[i], 17, paper);
        if (i == 4 && kitchen_->oven.item) {
            const float time = kitchen_->oven.station.getCookingTime();
            const auto text = time >= 5 ? "烧焦" : time >= 3 ? "已熟" : "加热中";
            label({px-51, py+21, 102, 23}, text, 15);
            fill({px-29, py+44, 58, 5}, 0xD3B08D, 2);
            fill({px-29, py+44, 58*std::min(1.f, time/5), 5}, time >= 5 ? 0xC7452C : moss, 2);
        }
        if (i == 6 && kitchen_->counter.isOccupied()) {
            label({px-45, py+21, 90, 23}, "有餐盘", 15);
        }
    }
    const float px = x(player.position.x), py = y(player.position.y);
    fill({px-18, py-2, 36, 10}, 0xD0A482, 5);
    if (hasBaker) {
        view.chefImage = {px-32, py-60, 64, 64};
        view.chefRow = facing_;
        view.chefColumn = walking_ ? 2 + static_cast<int>(animationTime_ * 8) % 4 :
                                    static_cast<int>(animationTime_ * 2);
    } else {
        fill({px-12, py-24, 24, 24}, moss, 12);
    }
    label({100, 105, 760, 40}, "WASD 移动    F 使用工位或交单    Esc 暂停", 20);
    label({100, 575, 760, 46}, std::string("手持 ") + hand(player) + "　｜　" + notice_, 18);
    view.tiles.insert(view.tiles.begin(), floor.begin(), floor.end());
    return view;
}

}  // namespace restaurant
