#include "ChoppingStation.h"
bool ChoppingStation::chopIngredient (Ingredient& ingredient)
{
    if (isOccupied())//工位被占用，不能进行加工
        return false;
    if (!ingredient.canBeChopped())//检查是否能切配
        return false;

    //工位空闲且可以切配
    occupy();//先占用工位

    ingredient.chop();
    release();//切配完毕，释放工位
    return true;
}
bool ChoppingStation::placeIngredient(Ingredient& ingredient)
{
    if (currentIngredient || ingredient.isPlated() || !chopIngredient(ingredient))
        return false;
    currentIngredient = &ingredient;
    occupy();
    return true;
}

Ingredient* ChoppingStation::takeIngredient()
{
    auto result = currentIngredient;
    if (!result) return nullptr;
    currentIngredient = nullptr;
    release();
    return result;
}
