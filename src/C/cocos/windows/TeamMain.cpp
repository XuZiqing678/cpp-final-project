#include "cocos2d.h"
#include "../RestaurantLayer.h"

#ifdef RESTAURANT_TEAM_MAP
#include "../TeamScene.h"
#endif

#include <windows.h>

namespace {
class TeamApp final : public cocos2d::Application {
    bool applicationDidFinishLaunching() override {
        auto* director = cocos2d::Director::getInstance();
        auto* view = cocos2d::GLViewImpl::createWithRect(
            "RestaurantTeam", cocos2d::Rect(0, 0, 1280, 720));
        if (!view) return false;
        director->setOpenGLView(view);
        view->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);
        cocos2d::FileUtils::getInstance()->addSearchPath("Resources", true);
        director->setDisplayStats(false);
        director->setAnimationInterval(1.0 / 60);
#ifdef RESTAURANT_TEAM_MAP
        auto* scene = restaurant::createTeamScene();
#else
        auto* scene = restaurant::RestaurantLayer::createPlayableScene();
#endif
        if (!scene) return false;
        director->runWithScene(scene);
        return true;
    }

    void applicationDidEnterBackground() override {
        auto* director = cocos2d::Director::getInstance();
        if (auto* scene = director->getRunningScene()) {
            for (auto* child : scene->getChildren()) {
                if (auto* layer = dynamic_cast<restaurant::RestaurantLayer*>(child)) {
                    layer->pauseGameplay();
                }
            }
        }
        director->stopAnimation();
    }

    void applicationWillEnterForeground() override {
        cocos2d::Director::getInstance()->startAnimation();
    }
};
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    TeamApp app;
    return cocos2d::Application::getInstance()->run();
}
