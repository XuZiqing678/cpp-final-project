#include "CookingStation.h"
#include "GameSession.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

// Keep checks and setup calls active in Release builds too.
#define CHECK(expr) do { \
    if (!(expr)) { \
        std::cerr << __FILE__ << ':' << __LINE__ << ": check failed: " #expr << '\n'; \
        std::exit(EXIT_FAILURE); \
    } \
} while (false)

namespace {
const auto vegan = RecipeType::VeganRoujiamo;
const auto allMeat = RecipeType::AllMeatRoujiamo;
const auto mixed = RecipeType::MeatAndVegetableRoujiamo;

void testSessionAndStove() {
    GameSession game({12, 30, {{3, allMeat, 5, 20}, {0, vegan, 4, 30}, {0, vegan, 8, 35}}});

    Ingredient lettuce(IngredientType::Lettuce);
    Ingredient bread(IngredientType::Bread);
    lettuce.chop();
    Plate veganPlate;
    CHECK(veganPlate.addIngredient(lettuce));
    CHECK(veganPlate.addIngredient(bread));

    CHECK(game.state() == SessionState::Ready && game.advance(1) == 0);
    CHECK(game.deliver(veganPlate).status == DeliveryStatus::NotPlaying);
    game.restart();
    CHECK(game.orders().size() == 2);
    const auto first = game.deliver(veganPlate);
    CHECK(first.status == DeliveryStatus::Accepted && first.orderId == 1 && game.score() == 30);
    CHECK(game.orders()[1].status == OrderStatus::Active);
    veganPlate.clear();
    CHECK(game.deliver(veganPlate).status == DeliveryStatus::InvalidDish);
    CHECK(game.score() == 30);
    CHECK(veganPlate.addIngredient(lettuce));
    CHECK(veganPlate.addIngredient(bread));

    Ingredient meat(IngredientType::Meat);
    meat.chop();
    CookingStation stove;
    CHECK(stove.startCooking(meat));
    stove.updateCooking(game.advance(2));
    game.pause();
    CHECK(game.state() == SessionState::Paused);
    stove.updateCooking(game.advance(10));
    CHECK(game.orders().size() == 2);
    CHECK(stove.getCookingTime() == 2);
    CHECK(game.remainingSeconds() == 10 && game.orders()[1].remainingSeconds == 6);
    CHECK(game.deliver(veganPlate).status == DeliveryStatus::NotPlaying);
    game.resume();
    stove.updateCooking(game.advance(3));
    CHECK(meat.isBurnt());
    CHECK(game.orders().size() == 3 && game.orders()[2].remainingSeconds == 3);
    CHECK(stove.takeIngredient());
    Plate burntPlate;
    CHECK(burntPlate.addIngredient(meat));
    CHECK(game.deliver(burntPlate).status == DeliveryStatus::Burnt && game.score() == 30);

    game.advance(3);
    CHECK(game.deliver(veganPlate).status == DeliveryStatus::OrderExpired && game.score() == 30);
    CHECK(game.advance(20) == 4);
    CHECK(game.state() == SessionState::Finished && game.targetReached());
    CHECK(game.deliver(veganPlate).status == DeliveryStatus::NotPlaying);

    game.restart();
    CHECK(game.state() == SessionState::Playing && game.score() == 0);
    CHECK(game.remainingSeconds() == 12 && game.orders().size() == 2);
    CHECK(game.orders()[0].status == OrderStatus::Active);

    Ingredient cookedMeat(IngredientType::Meat);
    Ingredient anotherBread(IngredientType::Bread);
    cookedMeat.chop();
    cookedMeat.cook();
    Plate meatPlate;
    CHECK(meatPlate.addIngredient(cookedMeat));
    CHECK(meatPlate.addIngredient(anotherBread));
    CHECK(game.deliver(meatPlate).status == DeliveryStatus::NoMatchingOrder && game.score() == 0);

    game.advance(4);
    const auto second = game.deliver(veganPlate);
    CHECK(second.status == DeliveryStatus::Accepted && second.orderId == 2 && game.score() == 35);
    CHECK(game.orders()[0].status == OrderStatus::Expired);
}

void testFractionalDeadlines() {
    GameSession shortGame({1, 10, {{0, vegan, 1, 10}}});
    shortGame.restart();
    for (int i = 0; i < 10; ++i) shortGame.advance(0.1);
    CHECK(shortGame.state() == SessionState::Finished && shortGame.remainingSeconds() == 0);
    CHECK(shortGame.orders()[0].status == OrderStatus::Expired);

    GameSession game({2, 10, {{0, vegan, 1, 10}, {1, mixed, 1, 10}, {1, allMeat, 5, 10}}});
    game.restart();
    for (int i = 0; i < 9; ++i) game.advance(0.1);
    CHECK(game.orders().size() == 1 && game.orders()[0].status == OrderStatus::Active);
    game.advance(0.1);
    CHECK(game.orders().size() == 3);
    CHECK(game.orders()[0].status == OrderStatus::Expired && game.orders()[0].remainingSeconds == 0);
    CHECK(game.orders()[1].recipe == mixed && game.orders()[1].remainingSeconds == 1);
    CHECK(game.orders()[2].recipe == allMeat && game.orders()[2].remainingSeconds == 5);
    for (int i = 0; i < 10; ++i) game.advance(0.1);
    CHECK(game.state() == SessionState::Finished && game.remainingSeconds() == 0);
    CHECK(game.orders()[1].status == OrderStatus::Expired);
    CHECK(game.orders()[2].status == OrderStatus::Unfinished);
    CHECK(!game.targetReached());
    game.resume();
    CHECK(game.state() == SessionState::Finished && game.advance(1) == 0);
}

void testBatchAndDishes() {
    GameSession game({10, 50, {{3, mixed, 6, 30}, {1, vegan, 2, 10}, {3, allMeat, 5, 20}}});
    game.restart();
    CHECK(game.orders().empty());
    CHECK(game.advance(4) == 4);
    CHECK(game.orders().size() == 3);
    CHECK(game.orders()[0].status == OrderStatus::Expired);
    CHECK(game.orders()[1].recipe == mixed && game.orders()[1].remainingSeconds == 5);
    CHECK(game.orders()[2].recipe == allMeat && game.orders()[2].remainingSeconds == 4);

    Ingredient meat(IngredientType::Meat), bread(IngredientType::Bread);
    Ingredient lettuce(IngredientType::Lettuce);
    Plate plate;
    meat.chop();
    CHECK(plate.addIngredient(meat));
    CHECK(plate.addIngredient(bread));
    CHECK(game.deliver(plate).status == DeliveryStatus::InvalidDish);
    CHECK(game.score() == 0 && game.orders()[2].status == OrderStatus::Active);
    plate.clear();
    meat.cook();
    CHECK(plate.addIngredient(bread));
    CHECK(plate.addIngredient(meat));
    const auto accepted = game.deliver(plate);
    CHECK(accepted.status == DeliveryStatus::Accepted && accepted.orderId == 3 && accepted.points == 20);
    CHECK(game.score() == 20);
    plate.clear();

    lettuce.chop();
    CHECK(plate.addIngredient(lettuce));
    CHECK(plate.addIngredient(bread));
    CHECK(plate.addIngredient(meat));
    const auto second = game.deliver(plate);
    CHECK(second.status == DeliveryStatus::Accepted && second.orderId == 2 && second.points == 30);
    CHECK(game.score() == 50 && game.targetReached());
    CHECK(game.deliver(plate).status == DeliveryStatus::NoMatchingOrder && game.score() == 50);
    plate.clear();
    game.advance(6);
    CHECK(game.orders()[1].status == OrderStatus::Completed);
    CHECK(game.orders()[2].status == OrderStatus::Completed);
    CHECK(game.score() == 50);
}

bool rejectsLevel(const LevelConfig& config) {
    try {
        GameSession game(config);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testInvalidInputs() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK(rejectsLevel({10, 10, {}}));
    CHECK(rejectsLevel({10, 11, {{0, vegan, 5, 10}}}));
    CHECK(rejectsLevel({10, 10, {{0, static_cast<RecipeType>(99), 5, 10}}}));
    CHECK(rejectsLevel({inf, 10, {{0, vegan, 5, 10}}}));
    CHECK(rejectsLevel({10, 0, {{0, vegan, 5, 10}}}));
    CHECK(rejectsLevel({10, 10, {{10, vegan, 5, 10}}}));
    CHECK(rejectsLevel({10, 10, {{nan, vegan, 5, 10}}}));
    CHECK(rejectsLevel({10, 10, {{0, vegan, 0, 10}}}));
    CHECK(rejectsLevel({10, 10, {{0, vegan, 5, 0}, {1, mixed, 5, 10}}}));

    GameSession game({10, 10, {{0, vegan, 5, 10}}});
    game.restart();
    CHECK(game.advance(-1) == 0 && game.advance(0) == 0);
    CHECK(game.advance(nan) == 0 && game.advance(inf) == 0);
    CHECK(game.remainingSeconds() == 10 && game.orders()[0].remainingSeconds == 5);
}
} // namespace

int main() {
    testSessionAndStove();
    testFractionalDeadlines();
    testBatchAndDishes();
    testInvalidInputs();
    std::cout << "Part C session checks passed\n";
}
