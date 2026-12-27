#include <iostream>
#include <vector>

#include "Ingredient.h"
#include "Workstation.h"
#include "ChoppingStation.h"
#include "CookingStation.h"
#include "Plate.h"
#include "Recipe.h"
#include "PlatingStation.h"
#include "TrashStation.h"
using namespace std;


int main()
{
    // 创建两种食材
    /*Ingredient meat(IngredientType::Meat);
    Ingredient lettuce(IngredientType::Lettuce);
    Ingredient bread(IngredientType::Bread);*/

    

    //// 查看刚创建的肉
    //cout << "Ingredient: " << meat.getTypeName() << endl;
    //cout << "Chopped: " << meat.isChopped() << endl;
    //cout << "Cooked: " << meat.isCooked() << endl;
    //cout << "Burnt: " << meat.isBurnt() << endl;

    //cout << endl;

    //cout << "Meat can be chopped:" << meat.canBeChopped() << endl;
    //cout << "Meat can be cooked:" << meat.canBeCooked() << endl;
    //cout << "Lettuce can be chopped:" << lettuce.canBeChopped() << endl;
    //cout << "Lettuce can be cooked:" << lettuce.canBeCooked() << endl;
    //cout << endl;
    //// 对肉进行切配和加热
    //meat.chop();
    //meat.cook();

    //cout << "After processing:" << endl;
    //cout << "Chopped: " << meat.isChopped() << endl;
    //cout << "Cooked: " << meat.isCooked() << endl;
    //cout << "Burnt: " << meat.isBurnt() << endl;
    //cout << "Meat can be chopped:" << meat.canBeChopped() << endl;
    //cout << "Meat can be cooked:" << meat.canBeCooked() << endl;
    //cout << endl;

    //// 将生菜烧焦，测试烧焦状态
    //lettuce.burn();

    //cout << "Lettuce burnt: " << lettuce.isBurnt() << endl;

    //cout << endl;

    ////检测占用状态
    //ChoppingStation station;

    ////cout << station.isOccupied() << endl;
    ////station.occupy();
    ////cout << station.isOccupied() << endl;
    ////station.release();
    ////cout << station.isOccupied() << endl;

    //cout << station.chopIngredient(meat) << endl;
    //cout << meat.isChopped() << endl;
    //cout<< station.isOccupied() << endl;


    //cout<<station.chopIngredient(bread)<<endl;
    //cout << bread.isChopped() << endl;
    ////cout<< station.isOccupied() << endl;
     

    //CookingStation station;
    //station.occupy();
    //cout << station.getCookingTime() << endl;
    ////station.updateCookingTime(0.5);
    //cout << station.getCookingTime() << endl;


    //加热测试
    /*Ingredient meat(IngredientType::Meat);
    Ingredient bread(IngredientType::Bread);

    ChoppingStation station_chop;
    station_chop.chopIngredient(meat);
    CookingStation station_cook;
    cout << station_cook.startCooking(meat) << endl;
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);

    cout << meat.isCooked() << endl;
    
    cout << meat.isBurnt() << endl;
    cout << station_cook.isOccupied() << endl;
    station_cook.takeIngredient();
    cout << station_cook.isOccupied() << endl;*/
    /*test(meat);
    cout << meat.isChopped() << endl;
    return 0;*/

    /*Ingredient meat(IngredientType::Meat);
    Ingredient* currentIngredient  = nullptr;
    currentIngredient = &meat;
    cout << (currentIngredient != nullptr) << endl;
    currentIngredient->cook();
    cout<<currentIngredient->isCooked() << endl;*/


    //测试装盘
    //Ingredient meat(IngredientType::Meat);
    Ingredient meat(IngredientType::Meat);
    Ingredient bread(IngredientType::Bread);

    ChoppingStation station_chop;
    station_chop.chopIngredient(meat);
    CookingStation station_cook;
    cout << station_cook.startCooking(meat) << endl;
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);
    station_cook.updateCooking(1.0f);
    cout << meat.isCooked() << endl;

    cout << meat.isBurnt() << endl;
    cout << station_cook.isOccupied() << endl;
    station_cook.takeIngredient();
    cout << station_cook.isOccupied() << endl;
    Plate plate;
    PlatingStation station_plate;


    station_plate.placePlate(plate);
    station_plate.addIngredient(meat);
    station_plate.addIngredient(bread);
    Recipe recipe;
    cout << recipe.checkRecipe(RecipeType::MeatAndVegetableRoujiamo, plate) << endl;

    cout << recipe.checkRecipe(RecipeType::AllMeatRoujiamo, plate) << endl;

    Plate* get_plate=station_plate.takePlate();
    if (get_plate)cout << get_plate->getIngredientCount() << endl;
    cout << station_plate.isOccupied() << endl;
    cout << station_cook.startCooking(meat) << endl;
    

    //cout << "---------------" << endl;
    //TrashStation station_trash;
    //cout<<station_trash.discardIngredient(&meat);
    //cout<<station_trash.discardIngredient(&bread);
    //cout<<station_trash.discardIngredient(nullptr);
    //Plate plate;
    /*Ingredient meat(IngredientType::Meat);
    PlatingStation station_plate;
    station_plate.placePlate(plate);

    station_plate.addIngredient(meat);
    
    Plate* takenPlate = station_plate.takePlate();
    if (takenPlate)
    {
        takenPlate->printIngredients();
    }
    cout << station_plate.isOccupied() << endl;
    */

    //cout << meat.isCooked() << endl;
    //RecipeRequirement sandwich = { 1,1,1 };
    //cout << sandwich.meatCount << endl;
    //cout << sandwich.lettuceCount << endl;
    //cout << sandwich.lettuceCount << endl;

    /*Plate plate;
    Plate plate2;
    Ingredient lettuce(IngredientType::Lettuce);

    PlatingStation station_plate;
    station_plate.placePlate(plate);

    cout << station_plate.addIngredient(meat) << endl;
    
    cout << station_plate.addIngredient(meat) << endl;
    
    cout << plate2.addIngredient(meat) << endl;
    plate.clear();
    cout << station_plate.addIngredient(meat) << endl;*/



}
