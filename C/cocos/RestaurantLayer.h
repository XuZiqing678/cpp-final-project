#pragma once

#include "../RestaurantBoard.h"
#include "2d/CCLayer.h"

#include <functional>
#ifdef RESTAURANT_ENABLE_PLAYABLE
#include "../KitchenPlay.h"
#endif

namespace cocos2d {
class DrawNode;
class Label;
class Scene;
class Sprite;
}

namespace restaurant {

// The returned node is a fresh kitchen with its player as a child.
// Its update(float) advances cooking. The layer drives it exactly once per frame.
class RestaurantLayer : public cocos2d::Layer {
public:
    using KitchenFactory = std::function<cocos2d::Node*(int, RestaurantLayer&)>;
    static cocos2d::Scene* createScene(KitchenFactory factory);
#ifdef RESTAURANT_ENABLE_PLAYABLE
    static cocos2d::Scene* createPlayableScene();
#endif

    // Call from the delivery counter. A consumes the plate immediately on Accepted.
    DeliveryResult deliver(const Plate& plate);
    bool playing() const;
    void pauseGameplay();
    // The factory can register its input latch reset for the current round.
    void setKitchenInputPauseHandler(std::function<void(bool)> handler);
    void setKitchenLoadError(std::string message);
    void update(float dt) override;

private:
    bool initBoard(KitchenFactory factory);
    void press(Action action);
    void repaint();

    KitchenFactory factory_;
    std::function<void(bool)> kitchenInputPause_;
    RestaurantBoard board_;
    Board view_;
    cocos2d::Node* kitchen_ = nullptr;  // All node lifetimes belong to the scene tree.
    cocos2d::DrawNode* panels_ = nullptr;
    cocos2d::Sprite* chefImage_ = nullptr;
    std::vector<cocos2d::Label*> labels_;
    float sincePaint_ = 0;
    std::string loadError_;
    bool escapeHeld_ = false;
#ifdef RESTAURANT_ENABLE_PLAYABLE
    std::unique_ptr<KitchenPlay> playable_;
#endif
};

}  // namespace restaurant
