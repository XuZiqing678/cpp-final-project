#pragma once
#include "Workstation.h"
#include "Ingredient.h"
class CookingStation :public Workstation
{
private:
    float cookingTime;
    Ingredient* currentIngredient = nullptr;//记录当前正在加热的食材
    static constexpr float COOK_TIME = 3.0f;//食材加热至可食用状态时间下限
    static constexpr float BURN_TIME = 5.0f;//食材烧焦时间下限
    bool cookingFinished = false;///加热是否完成
public:
    Ingredient* getIngredient() const { return currentIngredient; }
    Ingredient* takeIngredientPtr();

    CookingStation();//构造函数初始化
    
    float getCookingTime()const;//返回当前加热时间
    
    void occupy();//占用工位
    
    void updateCooking(float deltaTime);
    
    bool startCooking(Ingredient& ingredient);
    
    bool takeIngredient();//拿走食材释放工位

};
