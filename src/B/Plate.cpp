#include "Plate.h"
#include <iostream>

bool Plate:: addIngredient(Ingredient& ingredient)// 添加食材,接收引用而不是复制
{
    if (ingredient.isPlated())return false;//已经在盘子里
    ingredients.push_back(&ingredient);
    ingredient.setPlated(true);
    return true;
}

bool Plate:: isEmpty() const//判断盘子是否为空
{
    return ingredients.empty();
}

std::size_t Plate:: getIngredientCount() const// 返回食材数量
{
    return ingredients.size();
}

void Plate:: printIngredients() const//输出盘子中的食材类型名称
{
    for (size_t i = 0; i < ingredients.size(); ++i)
    {
        std::cout << ingredients[i]->getTypeName() << '\n';
    }
}

const std::vector<Ingredient*>& Plate:: getIngredients() const
{
    return ingredients;
}

void Plate:: clear()//清空餐盘，但不会删除食材对象
{
    if (ingredients.empty())return;
    for (size_t i = 0; i < ingredients.size(); ++i)
        ingredients[i]->setPlated(false);

    ingredients.clear();
}