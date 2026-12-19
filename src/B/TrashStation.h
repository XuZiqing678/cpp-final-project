#pragma once
#include "Ingredient.h"
#include "Workstation.h"
class TrashStation :public Workstation
{
public:
    bool discardIngredient(Ingredient* ingredient);
    
};