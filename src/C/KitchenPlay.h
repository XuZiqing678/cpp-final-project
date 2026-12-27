#pragma once

#include "KitchenSession.h"
#include "RestaurantBoard.h"

#include <array>
#include <memory>

namespace restaurant {

enum class PlayKey { Left, Right, Up, Down, Use, Pause };

class KitchenPlay {
public:
    void press(Action action);
    void key(PlayKey key, bool down);
    void clearInput();
    void advance(double seconds);
    Board draw(bool hasBaker) const;
    const RestaurantBoard& board() const { return board_; }
    const kitchen::KitchenSession* kitchen() const { return kitchen_.get(); }

private:
    bool playing() const;
    void use();
    float orientation() const;

    RestaurantBoard board_;
    std::unique_ptr<kitchen::KitchenSession> kitchen_;
    std::array<bool, 6> keys_{};
    int facing_ = 0;
    bool walking_ = false;
    double animationTime_ = 0;
    std::string notice_;
};

}  // namespace restaurant
