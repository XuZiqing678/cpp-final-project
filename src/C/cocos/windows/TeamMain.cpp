#include "cocos2d.h"
#include "../RestaurantLayer.h"

#ifdef RESTAURANT_TEAM_MAP
#include "../TeamScene.h"
#endif

#include <windows.h>
#include <algorithm>

namespace {
class TeamApp final : public cocos2d::Application {
    bool applicationDidFinishLaunching() override {
        auto* director = cocos2d::Director::getInstance();
        int width = 1280;
        int height = 720;
        RECT workArea{};
        if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0)) {
            const int availableWidth = workArea.right - workArea.left - 40;
            const int availableHeight = workArea.bottom - workArea.top - 80;
            if (availableWidth > 0 && availableHeight > 0) {
                width = (std::min)(width, (std::min)(availableWidth, availableHeight * 16 / 9));
                height = width * 9 / 16;
            }
        }
        auto* view = cocos2d::GLViewImpl::createWithRect(
            "RestaurantTeam", cocos2d::Rect(0, 0, width, height));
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
    SetProcessDPIAware();
    TeamApp app;
    return cocos2d::Application::getInstance()->run();
}
