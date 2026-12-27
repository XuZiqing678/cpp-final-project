#include "GameSession.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

GameSession::GameSession(LevelConfig level, bool rewardStreak)
    : level_(std::move(level)), rewardStreak_(rewardStreak) {
    if (!std::isfinite(level_.timeLimitSeconds) || level_.timeLimitSeconds <= 0 ||
        level_.targetScore <= 0) {
        throw std::invalid_argument("A level needs a positive time limit and target score");
    }
    std::int64_t availablePoints = 0;
    for (const ScheduledOrder& order : level_.orders) {
        if (!std::isfinite(order.appearsAtSeconds) || order.appearsAtSeconds < 0 ||
            order.appearsAtSeconds >= level_.timeLimitSeconds ||
            !std::isfinite(order.durationSeconds) || order.durationSeconds <= 0 ||
            order.points <= 0 || !OrderManager::supports(order.recipe)) {
            throw std::invalid_argument("Invalid scheduled order");
        }
        availablePoints += order.points;
    }
    if (level_.targetScore > availablePoints) {
        throw std::invalid_argument("Base points must suffice to reach the target");
    }
    std::stable_sort(level_.orders.begin(), level_.orders.end(),
                     [](const ScheduledOrder& left, const ScheduledOrder& right) {
                         return left.appearsAtSeconds < right.appearsAtSeconds;
                     });
}

void GameSession::restart() {
    elapsed_ = 0;
    score_ = 0;
    bonusScore_ = 0;
    comboDeadline_ = 0;
    nextOrder_ = 0;
    orders_.reset();
    addScheduledOrdersThrough(0);
    state_ = SessionState::Playing;
}

void GameSession::pause() {
    if (state_ == SessionState::Playing) {
        state_ = SessionState::Paused;
    }
}

void GameSession::resume() {
    if (state_ == SessionState::Paused) {
        state_ = SessionState::Playing;
    }
}

double GameSession::advance(double frameSeconds) {
    if (state_ != SessionState::Playing || !std::isfinite(frameSeconds) || frameSeconds <= 0) {
        return 0;
    }
    const double start = elapsed_;
    const std::size_t expiredBefore = expiredCount();
    double end = std::min(start + frameSeconds, level_.timeLimitSeconds);
    if (level_.timeLimitSeconds - end <= kClockTolerance) {
        end = level_.timeLimitSeconds;
    }
    addScheduledOrdersThrough(end);
    // A ticket very close to the frame boundary can have snapped time forwards.
    end = std::max(end, elapsed_);
    orders_.advance(end - elapsed_);
    elapsed_ = end;
    if (expiredCount() != expiredBefore) {
        comboDeadline_ = 0;
    }
    if (elapsed_ == level_.timeLimitSeconds) {
        orders_.close();
        comboDeadline_ = 0;
        state_ = SessionState::Finished;
    }
    return end - start;
}

DeliveryResult GameSession::deliver(const Plate& plate) {
    if (state_ != SessionState::Playing) {
        return {DeliveryStatus::NotPlaying};
    }
    DeliveryResult result = orders_.deliver(plate);
    if (result.status != DeliveryStatus::Accepted) {
        comboDeadline_ = 0;
        return result;
    }
    if (rewardStreak_) {
        if (comboRemaining() > 0) {
            result.bonus = 5;
            result.points += result.bonus;
            bonusScore_ += result.bonus;
        }
        comboDeadline_ = elapsed_ + 12;
    }
    score_ += result.points;
    return result;
}

double GameSession::comboRemaining() const {
    const double left = comboDeadline_ - elapsed_;
    return left > kClockTolerance ? left : 0;
}

double GameSession::nextOrderIn() const {
    if (nextOrder_ == level_.orders.size()) {
        return -1;
    }
    return level_.orders[nextOrder_].appearsAtSeconds - elapsed_;
}

void GameSession::addScheduledOrdersThrough(double time) {
    while (nextOrder_ < level_.orders.size() &&
           level_.orders[nextOrder_].appearsAtSeconds <= time + (time > 0 ? kClockTolerance : 0)) {
        const ScheduledOrder& order = level_.orders[nextOrder_];
        orders_.advance(order.appearsAtSeconds - elapsed_);
        elapsed_ = order.appearsAtSeconds;
        orders_.addOrder(order.recipe, order.durationSeconds, order.points);
        ++nextOrder_;
    }
}
