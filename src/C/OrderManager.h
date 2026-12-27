#pragma once

#include "Recipe.h"

#include <cstddef>
#include <cstdint>
#include <vector>

enum class OrderStatus { Active, Completed, Expired, Unfinished };

// Align fractional frames at a deadline, e.g. ten frames of 0.1 seconds.
constexpr double kClockTolerance = 1e-9;

struct Order {
    std::size_t id;
    RecipeType recipe;
    double remainingSeconds;
    int points;
    OrderStatus status;
    double durationSeconds;
};

enum class DeliveryStatus {
    Accepted,
    Burnt,
    InvalidDish,
    OrderExpired,
    NoMatchingOrder,
    NotPlaying,
};

struct DeliveryResult {
    DeliveryResult(DeliveryStatus status, std::size_t orderId = 0, int points = 0)
        : status(status), orderId(orderId), points(points) {}

    DeliveryStatus status;
    std::size_t orderId;
    std::int64_t points;  // Total awarded, including any bonus.
    int bonus = 0;
};

class OrderManager {
public:
    static bool supports(RecipeType recipe);
    void reset();
    void addOrder(RecipeType recipe, double durationSeconds, int points);
    void advance(double seconds);
    void close();
    DeliveryResult deliver(const Plate& plate);
    const std::vector<Order>& orders() const { return orders_; }
    std::size_t expiredCount() const { return expiredCount_; }

private:
    Recipe recipe_;
    std::vector<Order> orders_;
    std::size_t expiredCount_ = 0;
};
