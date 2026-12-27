#include "TrashStation.h"

bool TrashStation:: discardIngredient(Ingredient* ingredient)
{
    if (ingredient == nullptr)return false;
    return true;//食材生命周期由A管理创建删除
}
std::vector<Ingredient*> TrashStation::discardPlate(Plate& plate)
{
    auto items = plate.getIngredients();
    plate.clear();
    return items; // A owns the objects.
}
