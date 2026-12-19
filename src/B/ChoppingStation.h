#pragma once
#include "Workstation.h"
#include "Ingredient.h"
class ChoppingStation : public Workstation
{
public:
    bool chopIngredient(Ingredient& ingredient);
   
};