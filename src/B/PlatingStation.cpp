#include "PlatingStation.h"
PlatingStation:: PlatingStation()
{
    currentPlate = nullptr;
    //occupied在父类的构造函数中初始化
}
bool PlatingStation:: placePlate(Plate& plate)
{
    if (occupied || currentPlate != nullptr)//工位不空闲
        return false;
    currentPlate = &plate;
    occupy();
    return true;
}

bool PlatingStation:: addIngredient(Ingredient& ingredient)
{
    if (!currentPlate)return false;//放食物之前必须准备一个盘子
    return currentPlate->addIngredient(ingredient);//调用plate里面的函数
}

Plate* PlatingStation:: takePlate()
{
    if (!currentPlate)return nullptr;//如果盘子为空
    Plate* getPlate = currentPlate;
    currentPlate = nullptr;
    release();
    return getPlate;
}
    
