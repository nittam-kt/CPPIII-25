#pragma once

#include <UniDx.h>


// 前方宣言
class MapData;
namespace UniDx
{
    class Scene;
    class TextMesh;
}

// メインゲーム
class MainGame : public UniDx::Singleton<MainGame>
{
public:
    typedef std::pair<int, int> Index2;
    static constexpr int poolMapNum = 8;

    MainGame();
    virtual ~MainGame();

    void AddScore(int n);

    std::unique_ptr<UniDx::Scene> CreateScene();

    // プレイヤーが指定した位置で必要なマップを読み込んで準備する
    void prepareMap(UniDx::Vector3 pos);

protected:
    int score = 0;
    UniDx::TextMesh* scoreTextMesh = nullptr;
    std::vector< std::unique_ptr<MapData> > maps;
    UniDx::GameObject* mapRoot = nullptr;
    std::vector < std::unique_ptr<UniDx::GameObject> > registerPool;
    std::mutex registerMtx;

    void prepareMap_(UniDx::Vector3 pos);
    
    void loadAndRegister(MapData* map);

    void registerMapPool(std::unique_ptr<UniDx::GameObject> map)
    {
        registerMtx.lock();
        registerPool.push_back(move(map));
        registerMtx.unlock();
    }

    void registerMapAll();
};