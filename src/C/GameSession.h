#pragma once

#include "OrderManager.h"

#include <cstdint>
#include <vector>

struct ScheduledOrder {
    double appearsAtSeconds;
    RecipeType recipe;
    double durationSeconds;
    int points;
};

struct LevelConfig {
    double timeLimitSeconds;
    std::int64_t targetScore;
    std::vector<ScheduledOrder> orders;
};

enum class SessionState { Ready, Playing, Paused, Finished };

class GameSession {
public:
    explicit GameSession(LevelConfig level, bool rewardStreak = false);

    void restart();
    void pause();
    void resume();
    // Pass the returned gameplay time to kitchen workstations from the scene update.
    double advance(double frameSeconds);
    // On acceptance, the caller must consume the dish before handling another delivery.
    DeliveryResult deliver(const Plate& plate);

    SessionState state() const { return state_; }
    double remainingSeconds() const { return level_.timeLimitSeconds - elapsed_; }
    std::int64_t score() const { return score_; }
    std::int64_t targetScore() const { return level_.targetScore; }
    bool targetReached() const { return score_ >= level_.targetScore; }
    const std::vector<Order>& orders() const { return orders_.orders(); }
    std::size_t expiredCount() const { return orders_.expiredCount(); }
    std::int64_t bonusScore() const { return bonusScore_; }
    double comboRemaining() const;
    double nextOrderIn() const;  // -1 when all tickets have appeared.

private:
    void addScheduledOrdersThrough(double time);

    LevelConfig level_;
    SessionState state_ = SessionState::Ready;
    OrderManager orders_;
    std::size_t nextOrder_ = 0;
    double elapsed_ = 0;
    std::int64_t score_ = 0;
    bool rewardStreak_;
    double comboDeadline_ = 0;
    std::int64_t bonusScore_ = 0;
};
