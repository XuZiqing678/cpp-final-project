
#include "KitchenMap.h"

USING_NS_CC;

// 创建地图对象
KitchenMap* KitchenMap::createMap(KitchenLayout layout)
{
    KitchenMap* map = new (std::nothrow) KitchenMap();

    if (map)
        map->layout = layout;

    if (map && map->init())
    {
        map->autorelease();
        return map;
    }

    CC_SAFE_DELETE(map);
    return nullptr;
}

// 初始化地图
bool KitchenMap::init()
{
    if (!Layer::init())
        return false;

    createFloor();
    createWalls();
    if (layout == KitchenLayout::NightMarket)
        createNightMarketFurniture();
    else
        createFurniture();
    createUtilityStations();

    //runCounterVisualTest();
    
    // 初始化加工工位显示
    createProcessingUI();

    // 开启每帧更新
    scheduleUpdate();
    //runProcessingTest();
    return true;
}

// 绘制地板
void KitchenMap::createFloor()
{
    auto visibleSize = Director::getInstance()->getVisibleSize();
    auto origin = Director::getInstance()->getVisibleOrigin();

    const int tileSize = 64;

    int columns = ceil(visibleSize.width / tileSize);
    int rows = ceil(visibleSize.height / tileSize);

    for (int i = 0; i < columns; ++i)
    {
        for (int j = 0; j < rows; ++j)
        {
            auto floor = Sprite::create("floor.png");

            floor->setScale(1.03f);
            if (layout == KitchenLayout::NightMarket)
                floor->setColor(Color3B(178, 188, 224));

            floor->setPosition(Vec2(origin.x + i * tileSize + tileSize / 2, origin.y + j * tileSize + tileSize / 2));

            this->addChild(floor, 0);
        }
    }
}

// 绘制墙壁

void KitchenMap::createWalls()
{
    auto visibleSize = Director::getInstance()->getVisibleSize();
    auto origin = Director::getInstance()->getVisibleOrigin();

    const int tileSize = 64;

    int columns = ceil(visibleSize.width / tileSize);
    int rows = ceil(visibleSize.height / tileSize);

    // 上方墙壁
    for (int i = 0; i < columns; ++i)
    {
        auto wall = Sprite::create("wall.png");

        wall->setPosition(Vec2(origin.x + i * tileSize + tileSize / 2, origin.y + visibleSize.height - tileSize / 2 ));

        const auto center = wall->getPosition();
        obstacles.emplace_back(center.x - tileSize / 2, center.y - tileSize / 2,
                               tileSize, tileSize);
        this->addChild(wall, 1);
    }

    // 左侧墙壁
    for (int j = 0; j < rows; ++j)
    {
        auto wall = Sprite::create("wall.png");

        wall->setPosition(Vec2(origin.x + tileSize / 2, origin.y + j * tileSize + tileSize / 2));

        const auto center = wall->getPosition();
        obstacles.emplace_back(center.x - tileSize / 2, center.y - tileSize / 2,
                               tileSize, tileSize);
        this->addChild(wall, 1);
    }

    // 右侧墙壁，右下角留出入口
    for (int j = 1; j < rows - 1; ++j)
    {
        auto wall = Sprite::create("wall.png");

        wall->setPosition(Vec2(
            origin.x + visibleSize.width - tileSize / 2,
            origin.y + j * tileSize + tileSize / 2
        ));

        const auto center = wall->getPosition();
        obstacles.emplace_back(center.x - tileSize / 2, center.y - tileSize / 2,
                               tileSize, tileSize);
        this->addChild(wall, 1);
    }
}

// 绘制家具


void KitchenMap::createFurniture()
{
    auto visibleSize = Director::getInstance()->getVisibleSize();
    auto origin = Director::getInstance()->getVisibleOrigin();

    const int tileSize = 64;

    const float leftX = origin.x + 96;
    const float rightX = origin.x + visibleSize.width - 96;
    const float topY = origin.y + visibleSize.height - 64;
    const float bottomY = origin.y + 64;
    choppingPosition = Vec2(origin.x + 416, topY + 4);
    cookingPosition = Vec2(origin.x + 864, topY + 25);
    cookingInteractionPosition = Vec2(cookingPosition.x, topY - 56);
    obstacles.emplace_back(leftX - 32, topY - 24, 64, 64);
    obstacles.emplace_back(origin.x + 832, topY - 24, 64, 64);

    // 上方柜子和台面
    for (int i = 2; i < 19; ++i)
    {
        if (i == 13)//留个炉灶位置
            continue;
        float x = origin.x + i * tileSize + tileSize / 2;

        auto cupboard = Sprite::create("cupboard.png");

        if (cupboard != nullptr)
        {
            cupboard->setScaleX(1.5f);
            cupboard->setScaleY(2.5f);
            cupboard->setPosition(Vec2(x, topY));

            this->addChild(cupboard, 2);
        }

        // 第6格为砧板，不注册普通台面
        bool isOrdinary = (i != 6);

        addWorktop(x, topY + 4, true, isOrdinary);
    }

    //  左上角冰箱
    addFurniture("fridge.png",leftX,topY - 10,4, 1.5f);

    // 左侧台面
    for (int j = 2; j <= 8; ++j)
    {
        float y = origin.y + j * tileSize;

        // 第5、6、7格为食材取料区
        bool isOrdinary =(j != 5 && j != 6 && j != 7);

        addWorktop(leftX, y, false, isOrdinary);
    }

    // 右侧台面
    for (int j = 3; j <= 9; ++j)
    {
        float y = origin.y + j * tileSize;

        addWorktop(rightX, y);
    }

    //  下方台面
    for (int i = 1; i <= 16; ++i)
    {
        float x = origin.x + i * tileSize + tileSize / 2;

        // 第4格为取盘区
        // 第9格为出餐口
        bool isOrdinary = (i != 4 && i != 9);

        addWorktop(x, bottomY, false, isOrdinary);
        // The corner counter is approached from the aisle to its upper right.
        if (i == 1)
            counters.back().interactionPosition += Vec2(24, 16);
    }

    // 砧板  向上移动，使其位于台面上
    addFurniture("cuttingboard.png",origin.x + 416,topY + 39,4, 1.2f);

    // 炉灶
    addFurniture("stove.png",origin.x + 864,topY - 3,4, 1.7f);

    // 食材取料区
    const float foodOffsetY = -70.0f;//整体调整食材位置  负数表示向下偏移

    // 生菜
    addFurniture("lettuce.png",leftX, origin.y + 512 + foodOffsetY,4, 1.5f);

    // 肉
    addFurniture("meat.png",leftX, origin.y + 448 + foodOffsetY,4, 1.5f);

    // 面包
    addFurniture("bread.png",leftX, origin.y + 384 + foodOffsetY,4, 1.5f);
}


void KitchenMap::createNightMarketFurniture()
{
    const auto director = Director::getInstance();
    const auto origin = director->getVisibleOrigin();
    const float middleX = origin.x + director->getVisibleSize().width / 2;
    const float prepX = middleX - 288;
    const float stoveX = middleX + 224;
    const float prepY = origin.y + 424;
    const float stoveY = origin.y + 456;
    const float islandY = origin.y + 304;

    choppingPosition = Vec2(prepX, prepY);
    cookingPosition = Vec2(stoveX, stoveY + 25);
    cookingInteractionPosition = Vec2(stoveX, stoveY - 56);

    addWorktop(prepX, prepY, false, false);
    addFurniture("cuttingboard.png", prepX, prepY + 32, 4, 1.2f);
    obstacles.emplace_back(stoveX - 32, stoveY - 24, 64, 48);
    addFurniture("stove.png", stoveX, stoveY, 4, 1.7f);

    for (int offset : {-96, -32, 32, 96})
        addWorktop(middleX + offset, islandY);
    for (int offset : {-192, -128, 128, 192})
        addWorktop(middleX + offset, origin.y + 128);

    const IngredientType ingredients[] = {
        IngredientType::Bread, IngredientType::Meat, IngredientType::Lettuce
    };
    const char* sprites[] = {"bread.png", "meat.png", "lettuce.png"};
    for (int i = 0; i < 3; ++i)
    {
        const auto position = getIngredientSupplyPosition(ingredients[i]);
        addWorktop(position.x, position.y, false, false);
        addFurniture(sprites[i], position.x, position.y, 4, 1.5f);
    }

    const auto plate = getPlateSupplyPosition();
    addWorktop(plate.x, plate.y, false, false);
}

void KitchenMap::addFurniture(
    const std::string& fileName,
    float x,
    float y,
    int zOrder,
    float scale
)
{
    auto sprite = Sprite::create(fileName);

    if (sprite == nullptr)
    {
        CCLOG("Failed to load: %s", fileName.c_str());
        return;
    }

    sprite->setScale(scale);
    sprite->setPosition(Vec2(x, y));

    this->addChild(sprite, zOrder);
}

void KitchenMap::addWorktop(
    float x,
    float y,
    bool isTop,
    bool isOrdinary
)
{
    obstacles.emplace_back(x - 32, y - 24, 64, 48);
    if (isOrdinary)
        registerCounter(x, y);

    auto worktop = Sprite::create("worktop.png");

    if (worktop == nullptr)
        return;

    if (isTop)
    {
        // 上方台面
        worktop->setScale(2.7f, 3.0f);
        worktop->setPosition(Vec2(x + 28, y + 22));
    }
    else
    {
        // 左右及下方台面
        worktop->setScale(2.7f, 4.0f);
        worktop->setPosition(Vec2(x + 28, y + 28));
    }

    this->addChild(worktop, 3);

    // 只有普通台面才注册 CounterStation

}



void KitchenMap::createUtilityStations()
{
    auto origin = Director::getInstance()->getVisibleOrigin();


    //取盘区
    auto plate = DrawNode::create();

    // 餐盘外缘
    plate->drawSolidCircle(
        Vec2::ZERO,
        25.0f,
        0.0f,
        48,
        Color4F(0.85f, 0.85f, 0.85f, 1.0f)
    );

    // 餐盘内部
    plate->drawSolidCircle(
        Vec2::ZERO,
        19.0f,
        0.0f,
        48,
        Color4F(1.0f, 1.0f, 1.0f, 1.0f)
    );

    plate->setPosition(getPlateSupplyPosition());

    this->addChild(plate, 4);

    

    //出餐口

    auto delivery = DrawNode::create();

    // 绿色出餐区域
    delivery->drawSolidRect(
        Vec2(-26, -26),
        Vec2(26, 26),
        Color4F(0.25f, 0.55f, 0.3f, 1.0f)
    );

    // 箭头主体
    delivery->drawSegment(
        Vec2(0, 15),
        Vec2(0, -15),
        3.0f,
        Color4F::WHITE
    );

    // 左侧箭头
    delivery->drawSegment(
        Vec2(-10, -5),
        Vec2(0, -15),
        3.0f,
        Color4F::WHITE
    );

    // 右侧箭头
    delivery->drawSegment(
        Vec2(10, -5),
        Vec2(0, -15),
        3.0f,
        Color4F::WHITE
    );
    delivery->setPosition(getDeliveryPosition());

    this->addChild(delivery, 4);



    // 垃圾桶
    auto trash = DrawNode::create();

    // 垃圾桶外缘
    trash->drawSolidCircle(
        Vec2::ZERO,
        25.0f,
        0.0f,
        48,
        Color4F(0.55f, 0.60f, 0.63f, 1.0f)
    );

    // 垃圾桶内部边缘
    trash->drawSolidCircle(
        Vec2::ZERO,
        20.0f,
        0.0f,
        48,
        Color4F(0.28f, 0.32f, 0.35f, 1.0f)
    );

    // 垃圾桶内部的深色区域
    trash->drawSolidCircle(
        Vec2::ZERO,
        16.0f,
        0.0f,
        48,
        Color4F(0.12f, 0.14f, 0.16f, 1.0f)
    );

    trash->setPosition(getTrashPosition());

    this->addChild(trash, 4);
    const auto bin = getTrashPosition();
    obstacles.emplace_back(bin.x - 25, bin.y - 25, 50, 50);
}
Vec2 KitchenMap::getPlateSupplyPosition() const
{
    const auto position = layout == KitchenLayout::NightMarket ? Vec2(256, 128) : Vec2(288, 64);
    return Director::getInstance()->getVisibleOrigin() + position;
}

Vec2 KitchenMap::getCookingInteractionPosition() const
{
    return cookingInteractionPosition;
}

Vec2 KitchenMap::getDeliveryPosition() const
{
    const auto director = Director::getInstance();
    const auto position = layout == KitchenLayout::NightMarket
        ? Vec2(director->getVisibleSize().width - 192, 128)
        : Vec2(608, 64);
    return director->getVisibleOrigin() + position;
}

Rect KitchenMap::getWalkableBounds() const
{
    auto director = Director::getInstance();
    auto origin = director->getVisibleOrigin();
    auto size = director->getVisibleSize();
    return Rect(origin.x, origin.y + 64, size.width, size.height - 64);
}

Vec2 KitchenMap::getTrashPosition() const
{
    const auto position = layout == KitchenLayout::NightMarket ? Vec2(144, 128) : Vec2(1116, 64);
    return Director::getInstance()->getVisibleOrigin() + position;
}

Vec2 KitchenMap::getIngredientSupplyPosition(IngredientType type) const
{
    float y = 384;
    if (type == IngredientType::Meat)
        y = 448;
    else if (type == IngredientType::Lettuce)
        y = 512;
    const auto director = Director::getInstance();
    const auto position = layout == KitchenLayout::NightMarket
        ? Vec2(director->getVisibleSize().width - 160, y - 84)
        : Vec2(96, y - 70);
    return director->getVisibleOrigin() + position;
}

Vec2 KitchenMap::getPlayerSpawn(bool secondPlayer) const
{
    const float x = layout == KitchenLayout::NightMarket ? 416 : 200;
    return Director::getInstance()->getVisibleOrigin()
        + Vec2(x + (secondPlayer ? 60 : 0), 200);
}

void KitchenMap::refreshCookingVisual()
{
    refreshProcessingVisual(cookingVisual, cookingStation.getIngredient(), cookingPosition);
    refreshCookingProgress();
}

void KitchenMap::registerCounter(float x, float y)
{
    // 在 vector 末尾创建一个新的台面对象
    counters.emplace_back();

    // 获取刚刚创建的对象
    CounterBinding& counter = counters.back();

    // 编号从 0 开始
    counter.id = static_cast<int>(counters.size()) - 1;

    // 记录台面坐标
    counter.position = Vec2(x, y);
    counter.interactionPosition = counter.position;

    counter.itemVisual = nullptr;

    // 临时显示编号，方便检查绑定是否正确
    const bool showCounterIds = false;

    if (showCounterIds)
    {
        auto label = Label::createWithTTF(
            std::to_string(counter.id),
            "fonts/Marker Felt.ttf",
            20
        );

        if (label != nullptr)
        {
            label->setPosition(counter.position);
            this->addChild(label, 6);
        }
    }
}
const std::vector<KitchenMap::CounterBinding>&KitchenMap::getCounters() const
{
    return counters;
}
CounterStation* KitchenMap::getCounterById(int id)
{
    if (id < 0 || id >= static_cast<int>(counters.size()))
        return nullptr;

    return &counters[id].station;
}

Sprite* KitchenMap::createIngredientVisual(const Ingredient& ingredient,float scale)
{
    const char* fileName = nullptr;

    // 根据食材类型选择对应素材
    switch (ingredient.getType())
    {
    case IngredientType::Meat:
        fileName = "meat.png";
        break;

    case IngredientType::Lettuce:
        fileName = "lettuce.png";
        break;

    case IngredientType::Bread:
        fileName = "bread.png";
        break;

    default:
        return nullptr;
    }

    auto sprite = Sprite::create(fileName);

    if (sprite == nullptr)
        return nullptr;

    sprite->setScale(scale);
    std::string stateText;

    // 根据加工状态改变食材颜色
    if (ingredient.isBurnt())
    {
        sprite->setColor(Color3B(60, 60, 60));
        stateText = "BURNT";
    }
    else if (ingredient.isCooked())
    {
        sprite->setColor(Color3B(185, 135, 95));

        if (ingredient.isChopped())
            stateText = "CUT+COOKED";
        else
            stateText = "COOKED";
    }
    else if (ingredient.isChopped())
    {
        stateText = "CUT";
    }

    // 独立显示的食材添加状态文字  餐盘里的小食材暂时只使用颜色区分
    if (!stateText.empty() && scale >= 0.9f)
    {
        auto stateLabel = Label::createWithTTF(stateText,"fonts/Marker Felt.ttf",12);

        if (stateLabel != nullptr)
        {
            auto size = sprite->getContentSize();

            stateLabel->setPosition(Vec2(size.width / 2, size.height * 0.15f));

            stateLabel->enableOutline(Color4B::BLACK, 1);

            sprite->addChild(stateLabel, 1);
        }
    }
    return sprite;
}


Node* KitchenMap::createPlateVisual(const Plate& plate)
{
    // 餐盘整体节点
    auto plateNode = Node::create();

    // 绘制餐盘
    auto dish = DrawNode::create();

    // 餐盘外缘
    dish->drawSolidCircle(
        Vec2::ZERO,
        25.0f,
        0.0f,
        48,
        Color4F(0.85f, 0.85f, 0.85f, 1.0f)
    );

    // 餐盘内部
    dish->drawSolidCircle(
        Vec2::ZERO,
        19.0f,
        0.0f,
        48,
        Color4F::WHITE
    );

    plateNode->addChild(dish, 0);

    //显示餐盘中的食材

    const auto& ingredients = plate.getIngredients();

    // 盘中食材摆放位置
    Vec2 positions[4] =
    {
        Vec2(-10, 10),
        Vec2(10, 10),
        Vec2(-10, -10),
        Vec2(10, -10)
    };

    // 暂时最多单独显示四份食材
    size_t displayCount = ingredients.size();

    if (displayCount > 4)
        displayCount = 4;

    for (size_t i = 0; i < displayCount; ++i)
    {
        if (ingredients[i] == nullptr)
            continue;

        auto food = createIngredientVisual(*ingredients[i], 0.65f);

        if (food == nullptr)
            continue;

        // 只有一个食材时放在餐盘中央
        if (displayCount == 1)
        {
            food->setPosition(Vec2::ZERO);
        }
        else
        {
            food->setPosition(positions[i]);
        }

        plateNode->addChild(food, 1);
    }

    return plateNode;
}

void KitchenMap::refreshCounter(int id)
{
    // 检查编号是否合法
    if (id < 0 || id >= static_cast<int>(counters.size()))
        return;

    // 获取指定台面
    CounterBinding& counter = counters[id];


    //删除原来的显示节点
    if (counter.itemVisual != nullptr)
    {
        counter.itemVisual->removeFromParent();
        counter.itemVisual = nullptr;
    }

    //查询台面当前物品
    Ingredient* ingredient =counter.station.getIngredient();

    Plate* plate =counter.station.getPlate();

    Node* visual = nullptr;

    // 台面上有食材
    if (ingredient != nullptr)
    {
        visual = createIngredientVisual(*ingredient);
    }

    // 台面上有餐盘
    else if (plate != nullptr)
    {
        visual = createPlateVisual(*plate);
    }

    //显示新的物品

    if (visual != nullptr)
    {
        visual->setPosition(counter.position);

        this->addChild(visual, 4);

        counter.itemVisual = visual;
    }
}
void KitchenMap::runCounterVisualTest()
{
    const int id = 30;

    auto counter = getCounterById(id);

    if (counter == nullptr)
        return;

    // 立即放置肉
    counter->placeIngredient(testMeat);
    refreshCounter(id);

    // 2秒后取走肉
    scheduleOnce([this, id](float)
        {
            getCounterById(id)->takeIngredient();
            refreshCounter(id);

        }, 2.0f, "test_take");

    // 4秒后放置空餐盘
    scheduleOnce([this, id](float)
        {
            getCounterById(id)->placePlate(testPlate);
            refreshCounter(id);

        }, 4.0f, "test_plate");

    // 6秒后向餐盘中加入肉
    scheduleOnce([this, id](float)
        {
            getCounterById(id)->addIngredient(testMeat);
            refreshCounter(id);

        }, 6.0f, "test_add");

    // 8秒后取走餐盘
    scheduleOnce([this, id](float)
        {
            getCounterById(id)->takePlate();
            refreshCounter(id);

            testPlate.clear();

        }, 8.0f, "test_finish");
}

void KitchenMap::createProcessingUI()
{
    cookingProgress = DrawNode::create();
    cookingProgress->setPosition(cookingInteractionPosition + Vec2(0, -14));
    this->addChild(cookingProgress, 6);
    cookingProgress->setVisible(false);

    cookingStatus = Label::createWithTTF("COOKING", "fonts/Marker Felt.ttf", 16);
    if (cookingStatus != nullptr)
    {
        cookingStatus->setPosition(cookingInteractionPosition + Vec2(0, -32));
        this->addChild(cookingStatus, 6);
        cookingStatus->setVisible(false);
    }
}

void KitchenMap::refreshProcessingVisual(
    Node*& visual,
    Ingredient* ingredient,
    const Vec2& position
)
{
    // 删除原来的显示节点
    if (visual != nullptr)
    {
        visual->removeFromParent();
        visual = nullptr;
    }

    if (ingredient == nullptr)
        return;

    // 根据食材当前状态生成显示节点
    visual = createIngredientVisual(*ingredient, 1.0f);

    if (visual != nullptr)
    {
        visual->setPosition(position);
        this->addChild(visual, 5);
    }
}

bool KitchenMap::putIngredientOnChoppingStation(Ingredient& ingredient)
{
    if (!choppingStation.placeIngredient(ingredient))
        return false;

    refreshProcessingVisual(
        choppingVisual,
        choppingStation.getIngredient(),
        choppingPosition
    );

    return true;
}

Ingredient* KitchenMap::takeIngredientFromChoppingStation()
{
    Ingredient* result =
        choppingStation.takeIngredient();

    if (result != nullptr)
    {
        refreshProcessingVisual(
            choppingVisual,
            nullptr,
            choppingPosition
        );
    }

    return result;
}

bool KitchenMap::putIngredientOnCookingStation(
    Ingredient& ingredient)
{
    if (!cookingStation.startCooking(ingredient))
        return false;

    refreshProcessingVisual(
        cookingVisual,
        cookingStation.getIngredient(),
        cookingPosition
    );

    refreshCookingProgress();

    return true;
}

Ingredient* KitchenMap::takeIngredientFromCookingStation()
{
    Ingredient* result =
        cookingStation.takeIngredientPtr();

    if (result != nullptr)
    {
        refreshProcessingVisual(
            cookingVisual,
            nullptr,
            cookingPosition
        );

        refreshCookingProgress();
    }

    return result;
}


void KitchenMap::refreshCookingProgress()
{
    if (cookingProgress == nullptr)
        return;

    // 清除上一帧绘制的进度条
    cookingProgress->clear();

    Ingredient* ingredient =
        cookingStation.getIngredient();

    // 炉灶空闲，不显示进度条
    if (ingredient == nullptr)
    {
        cookingProgress->setVisible(false);

        if (cookingStatus != nullptr)
            cookingStatus->setVisible(false);

        return;
    }

    cookingProgress->setVisible(true);

    if (cookingStatus != nullptr)
        cookingStatus->setVisible(true);

    float time = cookingStation.getCookingTime();

    float progress = 0.0f;
    Color4F color = Color4F::YELLOW;
    std::string status = "COOKING";

    // 加热尚未完成
    if (time < 3.0f)
    {
        progress = time / 3.0f;
        color = Color4F::YELLOW;
        status = "COOKING";
    }
    // 加热完成，烧焦前的剩余时间
    else if (time < 5.0f)
    {
        progress = (5.0f - time) / 2.0f;
        color = Color4F::GREEN;
        status = "READY";
    }
    // 已烧焦
    else
    {
        progress = 1.0f;
        color = Color4F::RED;
        status = "BURNT";
    }

    // 绘制深色进度条背景
    cookingProgress->drawSolidRect(
        Vec2(-33, -7),
        Vec2(33, 7),
        Color4F(0.15f, 0.15f, 0.15f, 1.0f)
    );

    // 绘制当前进度
    if (progress > 0.0f)
    {
        cookingProgress->drawSolidRect(
            Vec2(-30, -4),
            Vec2(-30 + 60 * progress, 4),
            color
        );
    }

    if (cookingStatus != nullptr)
        cookingStatus->setString(status);
}
void KitchenMap::update(float dt)
{
    Ingredient* ingredient =
        cookingStation.getIngredient();

    // 炉灶没有食材，不需要更新
    if (ingredient == nullptr)
        return;

    // 记录更新前的食材状态
    bool wasCooked = ingredient->isCooked();
    bool wasBurnt = ingredient->isBurnt();

    // 调用之前编写的加热计时逻辑
    cookingStation.updateCooking(dt);

    // 只有食材状态发生变化才重新创建图片
    if (wasCooked != ingredient->isCooked() ||
        wasBurnt != ingredient->isBurnt())
    {
        refreshProcessingVisual(
            cookingVisual,
            ingredient,
            cookingPosition
        );
    }

    // 每帧刷新加热进度条
    refreshCookingProgress();
}

void KitchenMap::runProcessingTest()
{
    // 首先将肉放到砧板上
    putIngredientOnChoppingStation(testMeat);

    // 2秒后将切配完成的肉送入炉灶
    scheduleOnce([this](float)
        {
            auto ingredient =
                takeIngredientFromChoppingStation();

            if (ingredient != nullptr)
            {
                putIngredientOnCookingStation(*ingredient);
            }

        }, 2.0f, "processing_start");

    // 9秒后取出烧焦的肉，放在普通台面
    scheduleOnce([this](float)
        {
            auto ingredient =takeIngredientFromCookingStation();

            auto counter = getCounterById(30);

            if (counter != nullptr && ingredient != nullptr)
            {
                counter->placeIngredient(*ingredient);
                refreshCounter(30);
            }

        }, 9.0f, "processing_finish");
}

bool KitchenMap::discardIngredient(Ingredient* ingredient)
{
    return trashStation.discardIngredient(ingredient);
}
std::vector<Ingredient*> KitchenMap::discardPlate(
    Plate& plate)
{
    return trashStation.discardPlate(plate);
}


// 将食材放到普通台面
bool KitchenMap::putIngredientOnCounter(int id, Ingredient& ingredient)
{
    CounterStation* counter = getCounterById(id);

    if (counter == nullptr)
        return false;

    if (!counter->placeIngredient(ingredient))
        return false;

    refreshCounter(id);

    return true;
}


// 从普通台面取走食材
Ingredient* KitchenMap::takeIngredientFromCounter(int id)
{
    CounterStation* counter = getCounterById(id);

    if (counter == nullptr)
        return nullptr;

    Ingredient* ingredient = counter->takeIngredient();

    if (ingredient != nullptr)
        refreshCounter(id);

    return ingredient;
}


// 将餐盘放到普通台面
bool KitchenMap::putPlateOnCounter(
    int id, Plate& plate)
{
    CounterStation* counter = getCounterById(id);

    if (counter == nullptr)
        return false;

    if (!counter->placePlate(plate))
        return false;

    refreshCounter(id);

    return true;
}


// 从普通台面取走餐盘
Plate* KitchenMap::takePlateFromCounter(int id)
{
    CounterStation* counter = getCounterById(id);

    if (counter == nullptr)
        return nullptr;

    Plate* plate = counter->takePlate();

    if (plate != nullptr)
        refreshCounter(id);

    return plate;
}


// 向台面上的餐盘添加食材
bool KitchenMap::addIngredientToCounterPlate(
    int id, Ingredient& ingredient)
{
    CounterStation* counter = getCounterById(id);

    if (counter == nullptr)
        return false;

    if (!counter->addIngredient(ingredient))
        return false;

    refreshCounter(id);

    return true;
}

RecipeCheckResult KitchenMap::inspectDish(
    const Plate& plate,
    RecipeType& result
) const
{
    return recipe.identifyRecipe(plate, result);
}