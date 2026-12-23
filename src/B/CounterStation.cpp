#include "CounterStation.h"

bool CounterStation::placeIngredient(Ingredient& ingredient)
{
	if (occupied || currentIngredient || currentPlate)
		return false;

	if (ingredient.isPlated())	// 已经装盘的食材不能作为独立食材放置
		return false;
	currentIngredient = &ingredient;
	occupied = true;
	return true;
}
Ingredient* CounterStation::takeIngredient()
{
	if (!occupied || !currentIngredient)
		return nullptr;
	Ingredient* take_ingredient = currentIngredient;
	currentIngredient = nullptr;
	release();
	return take_ingredient;

}
bool CounterStation::placePlate(Plate& plate)
{
	if (occupied || currentIngredient || currentPlate)
		return false;
	currentPlate = &plate;
	occupied = true;
	return true;
}
Plate* CounterStation::takePlate()
{
	if (!occupied || !currentPlate)
		return nullptr;
	Plate* take_plate = currentPlate;
	currentPlate = nullptr;
	release();
	return take_plate;
}

bool CounterStation::addIngredient(Ingredient& ingredient)
{
	if (!currentPlate)
		return false;
	return currentPlate->addIngredient(ingredient);//调用plate里面的函数
}
Ingredient* CounterStation::getIngredient()const
{
	if (!occupied || !currentIngredient)
		return nullptr;
	return currentIngredient;
}
Plate* CounterStation::getPlate()const
{
	if (!occupied || !currentPlate)
		return nullptr;
	return currentPlate;
}