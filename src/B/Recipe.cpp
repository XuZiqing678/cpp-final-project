#include "Recipe.h"
#include <vector>
bool Recipe:: checkIngredientAmount(const RecipeRequirement& recipeTarget, const Plate& plate)const//检查菜品食材数量是否匹配
{
    const std::vector<Ingredient*>& ingredients = plate.getIngredients();

    int meatActualCount = 0;
    int lettuceActualCount = 0;
    int breadActualCount = 0;
    for (size_t i = 0; i < ingredients.size(); ++i)
    {
        if (ingredients[i]->getType() == IngredientType::Meat)
            ++meatActualCount;
        else if (ingredients[i]->getType() == IngredientType::Lettuce)
            ++lettuceActualCount;
        else if (ingredients[i]->getType() == IngredientType::Bread)
            ++breadActualCount;

    }
    if (meatActualCount != recipeTarget.meatCount)
        return false;
    if (lettuceActualCount != recipeTarget.lettuceCount)
        return false;
    if (breadActualCount != recipeTarget.breadCount)
        return false;
    return true;
}
bool Recipe:: checkIngredientState(const Plate& plate)const
{
    const std::vector<Ingredient*>& ingredients = plate.getIngredients();

    for (size_t i = 0; i < ingredients.size(); ++i)
    {
        if (ingredients[i]->isBurnt())//先统一判断食材是否烧焦
            return false;

        //再分食材类型判断
        if (ingredients[i]->getType() == IngredientType::Meat)//如果是肉
        {
            if (!ingredients[i]->isChopped())//必须切配
                return false;
            if (!ingredients[i]->isCooked())//必须加热
                return false;
        }

        if (ingredients[i]->getType() == IngredientType::Lettuce)//如果是生菜
        {
            if (!ingredients[i]->isChopped())//必须切配
                return false;
            if (ingredients[i]->isCooked())//不能加热
                return false;
        }

        if (ingredients[i]->getType() == IngredientType::Bread)//如果是面包
        {
            if (ingredients[i]->isChopped())//不能切配
                return false;
            if (ingredients[i]->isCooked())//不能加热
                return false;
        }


    }
    return true;

}

bool Recipe:: checkRecipe(const RecipeType& recipeType, const Plate& plate)const
{
    switch (recipeType)
    {
    case RecipeType::MeatAndVegetableRoujiamo:
    {
        if (!checkIngredientState(plate))return false;
        if (!checkIngredientAmount(meatAndVegetableRoujiamo, plate))return false;
        return true;
    }
    case RecipeType::VeganRoujiamo:
    {
        if (!checkIngredientState(plate))return false;
        if (!checkIngredientAmount(veganRoujiamo, plate))return false;
        return true;

    }
    case RecipeType::AllMeatRoujiamo:
    {
        if (!checkIngredientState(plate))return false;
        if (!checkIngredientAmount(allMeatRoujiamo, plate))return false;
        return true;
    }
    }
    return false;//传入的枚举值无效，返回false

}
RecipeCheckResult Recipe::identifyRecipe(const Plate& plate, RecipeType& result) const
{
    for (auto item : plate.getIngredients())
        if (item->isBurnt()) return RecipeCheckResult::Burnt;
    for (auto type : {RecipeType::MeatAndVegetableRoujiamo, RecipeType::VeganRoujiamo,
                      RecipeType::AllMeatRoujiamo}) {
        if (checkRecipe(type, plate)) {
            result = type;
            return RecipeCheckResult::Valid;
        }
    }
    return RecipeCheckResult::Invalid;
}
