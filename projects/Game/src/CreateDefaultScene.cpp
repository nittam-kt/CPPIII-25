// CreateDefaultScene.cpp
// デフォルトのシーンを生成します

#include <UniDx.h>
#include <UniDx/Scene.h>
#include <UniDx/TextMesh.h>

#include "MainGame.h"


std::unique_ptr<UniDx::Scene> CreateDefaultScene()
{
    MainGame::create();
    return MainGame::getInstance()->CreateScene();
}


void DestroyDefaultScene()
{
    MainGame::destroy();
}