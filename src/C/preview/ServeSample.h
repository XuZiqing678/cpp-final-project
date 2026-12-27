#pragma once

#include "../RestaurantBoard.h"

namespace restaurant {

// Preview only. Keep every ingredient alive until the non-owning plate is empty.
inline void serveSample(RestaurantBoard& board, Action action) {
    Ingredient bread(IngredientType::Bread);
    Ingredient lettuce(IngredientType::Lettuce);
    Ingredient meat(IngredientType::Meat);
    Plate plate;
    if (action == Action::ServeVegan || action == Action::ServeMixed) {
        lettuce.chop();
        plate.addIngredient(lettuce);
    }
    if (action == Action::ServeMeat || action == Action::ServeMixed ||
        action == Action::ServeRaw || action == Action::ServeBurnt) {
        if (action != Action::ServeRaw) {
            meat.chop();
            meat.cook();
            if (action == Action::ServeBurnt) meat.burn();
        }
        plate.addIngredient(meat);
    }
    if (plate.isEmpty()) return;
    plate.addIngredient(bread);
    board.deliver(plate);
    plate.clear();
}

}  // namespace restaurant
