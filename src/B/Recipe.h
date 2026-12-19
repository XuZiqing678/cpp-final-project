#pragma once
#include "Ingredient.h"
#include "Plate.h"

struct RecipeRequirement
{
    int meatCount;
    int lettuceCount;
    int breadCount;
};

enum class RecipeType//访问菜谱的接口
{
    MeatAndVegetableRoujiamo,
    VeganRoujiamo,
    AllMeatRoujiamo
};
class Recipe
{
private:
    RecipeRequirement meatAndVegetableRoujiamo = { 1,1,1 };//荤素搭配肉夹馍
    RecipeRequirement veganRoujiamo = { 0,1,1 };//全素肉夹馍
    RecipeRequirement allMeatRoujiamo = { 1,0,1 };//全荤肉夹馍

public:

    bool checkIngredientAmount(const RecipeRequirement& recipeTarget, const Plate& plate)const;//检查菜品食材数量是否匹配
    bool checkIngredientState(const Plate& plate)const;

    bool checkRecipe(const RecipeType& recipeType, const Plate& plate)const;
};

