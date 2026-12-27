#pragma once

#include "GameSession.h"

#include <string>
#include <vector>

namespace restaurant {

// Shared 1280 x 720 board. Coordinates run right and down from the top left.
// During play the kitchen fits in (0, 90, 960, 540).
enum class Action {
    None, Market, Night, Pause, Resume, Restart, Menu,
    ServeVegan, ServeMeat, ServeMixed, ServeBurnt, ServeRaw, SkipTen
};

struct Box {
    float x, y, w, h;
    bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

struct Tile {
    Box box;
    unsigned color;   // 0xRRGGBB
    float radius;
    std::string text; // Empty means solid fill. Otherwise draw centered text only.
    float fontSize;
    Action action;    // Only filled tiles have actions.
};

struct Board {
    bool showKitchen = false;
    Box chefImage{0, 0, 0, 0};
    int chefRow = 0;
    int chefColumn = 0;
    std::vector<Tile> tiles;
    Action hit(float x, float y) const;
};

class RestaurantBoard {
public:
    RestaurantBoard();
    Board draw(bool preview = false, bool hasChefImage = false) const;
    void press(Action action);
    double advance(double seconds);
    DeliveryResult deliver(const Plate& plate);
    const GameSession& session() const { return session_; }
    bool inMenu() const { return inMenu_; }
    int levelNumber() const { return level_; }

private:
    int level_ = 1;
    bool inMenu_ = true;
    GameSession session_;
    std::string feedback_;
    double feedbackTime_ = 0;
    bool success_ = false;
};

}  // namespace restaurant
