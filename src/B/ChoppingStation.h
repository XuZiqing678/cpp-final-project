#pragma once
#include "Workstation.h"
#include "Ingredient.h"
class ChoppingStation : public Workstation
{
    Ingredient* currentIngredient = nullptr;

public:
    bool placeIngredient(Ingredient& ingredient);
    Ingredient* getIngredient() const { return currentIngredient; }
    Ingredient* takeIngredient();
    bool chopIngredient(Ingredient& ingredient);
   
};