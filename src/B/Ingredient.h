#pragma once

// 食材种类
enum class IngredientType
{
    Meat,       // 肉
    Lettuce,    // 生菜
    Bread       // 面包
};

class Ingredient
{
private:
    // 食材自身数据
    IngredientType type;
    bool chopped;//切菜
    bool cooked;//熟
    bool burnt;//烧焦
    bool plated;//是否装盘
public:
    // 创建食材时，指定食材种类
    Ingredient(IngredientType type);
    // 获取食材种类
    IngredientType getType() const;

    // 获取食材种类对应的名称
    const char* getTypeName() const;

    //食材性质，是否能进行某种加工
    bool canBeChopped() const;
    bool canBeCooked() const;

    // 查询食材的加工状态
    bool isChopped() const;
    bool isCooked() const;
    bool isBurnt() const;
    bool isPlated()const;
    // 对食材进行加工
    void chop();
    void cook();
    void burn();
    void setPlated(bool value);
};

