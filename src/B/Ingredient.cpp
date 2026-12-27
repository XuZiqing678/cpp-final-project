#include "Ingredient.h"

// 构造函数：创建食材时初始化数据
Ingredient::Ingredient(IngredientType type)
{
    this->type = type;
    chopped = false;
    cooked = false;
    burnt = false;
    plated = false;
}

// 获取食材种类
IngredientType Ingredient::getType() const
{
    return type;
}

// 获取食材名称
const char* Ingredient::getTypeName() const
{
    switch (type)
    {
    case IngredientType::Meat:
        return "Meat";

    case IngredientType::Lettuce:
        return "Lettuce";

    case IngredientType::Bread:
        return "Bread";

    default:
        return "Unknown";
    }
}

//设定某种加工性质
bool Ingredient::canBeChopped() const
{
    if (type == IngredientType::Bread)//面包不能进行切配；生菜、肉可以进行切配
        return false;
    if (chopped||cooked||burnt)//不能重复切配
        return false;
    return true;

}
bool Ingredient::canBeCooked() const
{
    if (type == IngredientType::Bread|| type == IngredientType::Lettuce)//面包、生菜不能进行加热；肉可以进行加热
        return false;
    if (cooked || burnt)return false;//不能重复加热
    return true;
}
// 查询加工状态
bool Ingredient::isChopped() const
{
    return chopped;
}

bool Ingredient::isCooked() const
{
    return cooked;
}

bool Ingredient::isBurnt() const
{
    return burnt;
}
bool Ingredient::isPlated()const
{
    return plated;
}
// 切配食材
void Ingredient::chop()
{
    if (!canBeChopped())return;
    chopped = true;
}

// 加热食材
void Ingredient::cook()
{

    if (!canBeCooked())return;
    cooked = true;
}

// 将食材标记为烧焦
void Ingredient::burn()
{
    burnt = true;
    cooked = true;
}
//调整是否装盘
void Ingredient::setPlated(bool value)
{
    if (plated==value)return;
    plated = value;
}
