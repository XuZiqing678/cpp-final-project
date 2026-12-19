#pragma once
#include "Ingredient.h"
#include "Workstation.h"
#include "Plate.h"
#include <vector>
#include <cstddef>

class PlatingStation :public Workstation
{
private:
    Plate* currentPlate;
public:
    PlatingStation();

    bool placePlate(Plate& plate);
    

    bool addIngredient(Ingredient& ingredient);
    
    Plate* takePlate();
  
};
