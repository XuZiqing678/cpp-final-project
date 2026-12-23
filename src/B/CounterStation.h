#pragma once
#include "Workstation.h"
#include "Ingredient.h"
#include "Plate.h"

class CounterStation :public Workstation
{
private:
	Ingredient* currentIngredient = nullptr;
	Plate* currentPlate = nullptr;
public:
	bool placeIngredient(Ingredient& ingredient);

	Ingredient* takeIngredient();
	
	bool placePlate(Plate& plate);
	
	Plate* takePlate();
	

	bool addIngredient(Ingredient& ingredient);
	
	Ingredient* getIngredient()const;
	
	Plate* getPlate()const;
};