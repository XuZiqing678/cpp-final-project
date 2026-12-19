#pragma once
#include "Ingredient.h"
#include <vector>
#include <cstddef>

class Plate
{
private:
    // 保存食材的容器
    std::vector <Ingredient*> ingredients;

public:
    bool addIngredient(Ingredient& ingredient);// 添加食材,接收引用而不是复制
    
    bool isEmpty() const;//判断盘子是否为空
    
    std::size_t getIngredientCount() const;// 返回食材数量
    
    void printIngredients() const;//输出盘子中的食材类型名称
    
    const std::vector<Ingredient*>& getIngredients() const;
    void clear();//清空餐盘，但不会删除食材对象
};
