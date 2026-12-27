#include "OrderManager.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {
const std::array<RecipeType, 3> recipes{{
    RecipeType::MeatAndVegetableRoujiamo, RecipeType::VeganRoujiamo,
    RecipeType::AllMeatRoujiamo,
}};
}

bool OrderManager::supports(RecipeType recipe) {
    return std::find(recipes.begin(), recipes.end(), recipe) != recipes.end();
}

void OrderManager::reset() {
    orders_.clear();
    expiredCount_ = 0;
}

void OrderManager::addOrder(RecipeType recipe, double durationSeconds, int points) {
    if (!supports(recipe) || !std::isfinite(durationSeconds) || durationSeconds <= 0 || points <= 0) {
        throw std::invalid_argument("Invalid recipe, duration or points");
    }
    orders_.push_back({orders_.size() + 1, recipe, durationSeconds, points,
                       OrderStatus::Active, durationSeconds});
}

void OrderManager::advance(double seconds) {
    if (!std::isfinite(seconds) || seconds <= 0) {
        return;
    }
    for (Order& order : orders_) {
        if (order.status == OrderStatus::Active) {
            order.remainingSeconds -= seconds;
            if (order.remainingSeconds <= kClockTolerance) {
                order.remainingSeconds = 0;
                order.status = OrderStatus::Expired;
                ++expiredCount_;
            }
        }
    }
}

void OrderManager::close() {
    for (Order& order : orders_) {
        if (order.status == OrderStatus::Active) {
            order.status = OrderStatus::Unfinished;
            order.remainingSeconds = 0;
        }
    }
}

DeliveryResult OrderManager::deliver(const Plate& plate) {
    const auto& ingredients = plate.getIngredients();
    if (std::any_of(ingredients.begin(), ingredients.end(),
                    [](const Ingredient* ingredient) { return ingredient->isBurnt(); })) {
        return {DeliveryStatus::Burnt};
    }

    const auto dish = std::find_if(recipes.begin(), recipes.end(),
                                  [&](RecipeType type) { return recipe_.checkRecipe(type, plate); });
    if (dish == recipes.end()) {
        return {DeliveryStatus::InvalidDish};
    }

    // Earlier tickets are stored first. Never let an expired ticket hide a live one.
    bool hasExpiredOrder = false;
    for (Order& order : orders_) {
        if (order.recipe != *dish) {
            continue;
        }
        if (order.status == OrderStatus::Active) {
            order.status = OrderStatus::Completed;
            return {DeliveryStatus::Accepted, order.id, order.points};
        }
        hasExpiredOrder |= order.status == OrderStatus::Expired;
    }
    return {hasExpiredOrder ? DeliveryStatus::OrderExpired : DeliveryStatus::NoMatchingOrder};
}
