#pragma once


#include "cocos2d.h"
#include "CounterStation.h"
#include "ChoppingStation.h"
#include "CookingStation.h"
#include "TrashStation.h"
#include "Recipe.h"
#include <vector>

enum class KitchenLayout { MorningMarket, NightMarket };

class KitchenMap : public cocos2d::Layer
{
public:
    // 创建厨房地图
    static KitchenMap* createMap(KitchenLayout layout = KitchenLayout::MorningMarket);
    cocos2d::Vec2 getPlayerSpawn(bool secondPlayer) const;

    // 初始化地图
    virtual bool init() override;

    // 普通台面的绑定信息
    struct CounterBinding
    {
        int id;                    // 工位编号
        cocos2d::Vec2 interactionPosition;
        cocos2d::Vec2 position;     // 工位坐标
        CounterStation station;    // 对应的逻辑对象

        // 后续用于显示食材或者餐盘
        cocos2d::Node* itemVisual = nullptr;
    };

    // 查询全部普通台面
    const std::vector<CounterBinding>& getCounters() const;

    CounterStation* getCounterById(int id);

    // 刷新台面显示
    void refreshCounter(int id);
    // 普通台面交互
    bool putIngredientOnCounter(int id, Ingredient& ingredient);

    Ingredient* takeIngredientFromCounter(int id);

    bool putPlateOnCounter(int id, Plate& plate);

    Plate* takePlateFromCounter(int id);

    bool addIngredientToCounterPlate(int id,Ingredient& ingredient);
    // 每帧更新
    void update(float dt) override;

    // 切配工位交互
    bool putIngredientOnChoppingStation(Ingredient& ingredient);
    Ingredient* takeIngredientFromChoppingStation();

    // 加热工位交互
    bool putIngredientOnCookingStation(Ingredient& ingredient);
    Ingredient* takeIngredientFromCookingStation();

    // 垃圾桶交互
    bool discardIngredient(Ingredient * ingredient);
    std::vector<Ingredient*> discardPlate(Plate& plate);

    // 从取盘区获取空餐盘
    cocos2d::Vec2 getChoppingPosition() const { return choppingPosition; }
    cocos2d::Vec2 getCookingInteractionPosition() const;
    cocos2d::Vec2 getTrashPosition() const;
    cocos2d::Vec2 getDeliveryPosition() const;
    cocos2d::Rect getWalkableBounds() const;
    const std::vector<cocos2d::Rect>& getObstacles() const { return obstacles; }
    ChoppingStation& getChoppingStation() { return choppingStation; }
    CookingStation& getCookingStation() { return cookingStation; }
    TrashStation& getTrashStation() { return trashStation; }
    void refreshCookingVisual();
    // 获取取盘区位置
    cocos2d::Vec2 getPlateSupplyPosition() const;

    // 获取食材供应区位置
    cocos2d::Vec2 getIngredientSupplyPosition(IngredientType type) const;

    // 检验菜品
    RecipeCheckResult inspectDish(const Plate& plate,RecipeType& result) const;
private:

    Ingredient testMeat{ IngredientType::Meat };
    Plate testPlate;
    TrashStation trashStation;
    Recipe recipe;
    void runCounterVisualTest();

    // 绘制地板
    void createFloor();

    // 绘制墙壁
    void createWalls();

    // 绘制厨房家具
    void createFurniture();
    void createNightMarketFurniture();
    KitchenLayout layout = KitchenLayout::MorningMarket;

    void addFurniture(
        const std::string& fileName,
        float x,
        float y,
        int zOrder = 2,
        float scale = 1.0f
    );

    void addWorktop(
        float x,
        float y,
        bool isTop = false,
        bool isOrdinary = true
    );



    // 创建装盘区、出餐口和垃圾桶
    void createUtilityStations();

    // 保存所有普通台面
    std::vector<CounterBinding> counters;
    std::vector<cocos2d::Rect> obstacles;

    // 注册一个普通台面
    void registerCounter(float x, float y);

    // 创建食材显示节点
    cocos2d::Sprite* createIngredientVisual(
        const Ingredient& ingredient,
        float scale = 1.5f
    );

    // 创建餐盘显示节点
    cocos2d::Node* createPlateVisual(
        const Plate& plate
    );

    // 加工工位逻辑对象
    ChoppingStation choppingStation;
    CookingStation cookingStation;

    // 加工工位上的食材显示位置
    cocos2d::Vec2 choppingPosition;
    cocos2d::Vec2 cookingPosition;
    cocos2d::Vec2 cookingInteractionPosition;

    // 食材显示节点
    cocos2d::Node* choppingVisual = nullptr;
    cocos2d::Node* cookingVisual = nullptr;

    // 炉灶加热进度条及状态文字
    cocos2d::DrawNode* cookingProgress = nullptr;
    cocos2d::Label* cookingStatus = nullptr;

    // 初始化加工工位显示
    void createProcessingUI();

    // 刷新加工工位上的食材
    void refreshProcessingVisual(
        cocos2d::Node*& visual,
        Ingredient* ingredient,
        const cocos2d::Vec2& position
    );

    // 更新加热进度条
    void refreshCookingProgress();
    void runProcessingTest();

    
};
