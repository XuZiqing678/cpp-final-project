#pragma once
#include "Ingredient.h"
#include "Workstation.h"
#include "Plate.h"
class TrashStation :public Workstation
{
public:
    std::vector<Ingredient*> discardPlate(Plate& plate);
    bool discardIngredient(Ingredient* ingredient);
    
};