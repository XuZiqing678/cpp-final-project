#include "CookingStation.h"

CookingStation::CookingStation()//构造函数初始化
{
    cookingTime = 0;
}
float CookingStation:: getCookingTime()const//返回当前加热时间
{
    return cookingTime;
}
void CookingStation:: occupy()//占用工位
{
    Workstation::occupy();
    cookingFinished = false;
    cookingTime = 0;
}
void CookingStation:: updateCooking(float deltaTime)
{
    if (!occupied)
        return;//没有占用，直接返回
    if (currentIngredient == nullptr)//没有食材，不能加热
        return;
    cookingTime += deltaTime;
    if (cookingTime >= COOK_TIME && !cookingFinished)
    {
        cookingFinished = true;
        currentIngredient->cook();
    }
    /*
    * 测试：cout << "当前加热时间：" << cookingTime << endl;
    */
    if (cookingTime >= BURN_TIME && !currentIngredient->isBurnt())currentIngredient->burn();
}
bool CookingStation:: startCooking(Ingredient& ingredient)
{
    if (isOccupied())//工位被占用，不能进行加工
        return false;
    if (!ingredient.canBeCooked())//检查是否能加热
        return false;

    ///工位空闲且可以加热
    currentIngredient = &ingredient;
    occupy();//因为这是一个持续的加热过程，所以只是占用工位，其他由其他函数完成
    return true;
}
bool CookingStation:: takeIngredient()//拿走食材释放工位
{
    if (!isOccupied())//工位空闲
        return false;
    if (currentIngredient == nullptr)//没有食材
        return false;
    currentIngredient = nullptr;//把食材置空
    release();//释放工位
    return true;
}
Ingredient* CookingStation::takeIngredientPtr()
{
    auto result = currentIngredient;
    return takeIngredient() ? result : nullptr;
}
