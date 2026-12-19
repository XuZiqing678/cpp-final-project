#include "TrashStation.h"

bool TrashStation:: discardIngredient(Ingredient* ingredient)
{
    if (ingredient == nullptr)return false;
    return true;//食材生命周期由A管理创建删除
}