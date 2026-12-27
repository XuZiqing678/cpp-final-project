#pragma once
#include "Ingredient.h"
#include "Plate.h"

enum class RecipeCheckResult { Valid, Invalid, Burnt };

struct RecipeRequirement
{
    int meatCount;
    int lettuceCount;
    int breadCount;
};

enum class RecipeType//·ÃÎÊ²ËÆ×µÄ½Ó¿Ú
{
    MeatAndVegetableRoujiamo,
    VeganRoujiamo,
    AllMeatRoujiamo
};
class Recipe
{
private:
    RecipeRequirement meatAndVegetableRoujiamo = { 1,1,1 };//»çËØ´îÅäÈâ¼ĞâÉ
    RecipeRequirement veganRoujiamo = { 0,1,1 };//È«ËØÈâ¼ĞâÉ
    RecipeRequirement allMeatRoujiamo = { 1,0,1 };//È«»çÈâ¼ĞâÉ

public:
    RecipeCheckResult identifyRecipe(const Plate& plate, RecipeType& result) const;

    bool checkIngredientAmount(const RecipeRequirement& recipeTarget, const Plate& plate)const;//¼ì²é²ËÆ·Ê³²ÄÊıÁ¿ÊÇ·ñÆ¥Åä
    bool checkIngredientState(const Plate& plate)const;

    bool checkRecipe(const RecipeType& recipeType, const Plate& plate)const;
};

