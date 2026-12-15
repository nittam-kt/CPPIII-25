// CreateDefaultScene.cpp
// デフォルトのシーンを生成します

#include <numbers>

#include <UniDx.h>
#include <UniDx/Scene.h>
#include <UniDx/PrimitiveRenderer.h>
#include <UniDx/GltfModel.h>
#include <UniDx/Canvas.h>
#include <UniDx/TextMesh.h>
#include <UniDx/Font.h>
#include <UniDx/Image.h>
#include <UniDx/LightManager.h>

#include "CameraController.h"
#include "Player.h"
#include "LightController.h"
#include "Coin.h"

#include <thread>
#include "MainGame.h"
#include "MapData.h"


using namespace std;
using namespace UniDx;

// グローバル変数としてのマップ
unique_ptr<UniDx::GameObject> mapObj;

namespace
{
    constexpr float mapIntervalX = 22.0f;
    constexpr float mapIntervalZ = 22.0f;
    constexpr Vector3 loadingOffsetX(4.0f, 0.0f, 0.0f);
    constexpr Vector3 loadingOffsetZ(0.0f, 0.0f, 4.0f);

    MainGame::Index2 posToIndex(Vector3 pos)
    {
        int x = int(std::floor(pos.x / mapIntervalX + 0.5f));
        int z = int(std::floor(pos.z / mapIntervalZ + 0.5f));
        return std::make_pair(x, z);
    }

    Vector3 indexToLocalPos(MainGame::Index2 index)
    {
        return Vector3(
            index.first * mapIntervalX,
            0.0f,
            index.second * mapIntervalZ);
    }
}


unique_ptr<UniDx::Scene> MainGame::CreateScene()
{
    // -- プレイヤー --
    auto playerObj = make_unique<GameObject>(u8"プレイヤー",
        make_unique<GltfModel>(),
        make_unique<Rigidbody>(),
        make_unique<SphereCollider>(Vector3(0, 0.5f, 0)),
        make_unique<Player>()
        );
    playerObj->GetComponent<GltfModel>()->Load<VertexSkin>(
        u8"resource/ModularCharacterPBR.glb",
        u8"resource/SkinBasic.hlsl");
    playerObj->transform->localPosition = Vector3(0, 0, 0);
    playerObj->transform->localRotation = Quaternion::Euler(0, 180, 0);

    // キャラ
    auto emma = make_unique<GameObject>(u8"エマ",
        make_unique<GltfModel>(),
        make_unique<Rigidbody>(),
        make_unique<SphereCollider>(Vector3(0, 0.5f, 0))
    );
    emma->GetComponent<GltfModel>()->Load<VertexSkin>(
        u8"resource/mini_emma.glb",
        u8"resource/SkinBasic.hlsl");
    emma->transform->localPosition = Vector3(-2, 0, 3);
    emma->transform->localRotation = Quaternion::Euler(0, 90, 0);

    // -- カメラ --
    auto cameraBehaviour = make_unique<CameraController>();
    cameraBehaviour->player = playerObj->GetComponent<Player>();

    // -- ライト --
    LightManager::getInstance()->ambientColor = Color(0.4f, 0.4f, 0.4f, 1.0f);
    auto light = make_unique<GameObject>(u8"ディレクショナルライト", make_unique<Light>());
    light->transform->localPosition = Vector3(4, 3, -3);
    light->transform->localRotation = Quaternion::Euler(30, 60, 0.0f);

    // -- UI --
    auto font = make_shared<Font>();
    font->Load(u8"resource/M PLUS 1.spritefont");
    auto textMesh = make_unique<TextMesh>();
    textMesh->font = font;
    textMesh->text = u8"WASD:いどう\nIJKL:カメラ";

    auto textObj = make_unique<GameObject>(u8"テキスト", textMesh);
    textObj->transform->localPosition = Vector3(100, 20, 0);
    textObj->transform->localScale = Vector3(0.6f, 0.6f, 1.0f);

    auto scoreMesh = make_unique<TextMesh>();
    scoreMesh->font = font;
    scoreMesh->text = u8"0";
    scoreTextMesh = scoreMesh.get();

    auto scoreTextObj = make_unique<GameObject>(u8"スコア", scoreMesh);
    scoreTextObj->transform->localPosition = Vector3(480, 20, 0);

    auto canvas = make_unique<Canvas>();
    canvas->LoadDefaultMaterial(u8"resource");

    // マップのルートだけ作成
    auto mapRootObj = make_unique<GameObject>(u8"マップルート");
    mapRoot = mapRootObj.get();

    // シーンを作って戻す
    return make_unique<Scene>(

        make_unique<GameObject>(u8"オブジェクトルート",
            move(playerObj),
            move(emma)
        ),

        move(mapRootObj),

        move(light),

        make_unique<GameObject>(u8"カメラルート", Vector3(0, 4, -4),
            make_unique<Camera>(),
            move(cameraBehaviour)
        ),

        make_unique<GameObject>(u8"UI",
            move(canvas),
            move(textObj),
            move(scoreTextObj)
        )
    );
}


MainGame::MainGame()
{
}


MainGame::~MainGame()
{
}


void MainGame::AddScore(int n)
{
    score += n;
    scoreTextMesh->text = ToString(score);
}


void MainGame::prepareMap(Vector3 pos)
{
    prepareMap_(pos);
}


void MainGame::prepareMap_(Vector3 pos)
{
    // 位置からマップインデクスに
    auto index = posToIndex(pos);

    // そのインデクスに対応するマップを探す
    auto it = std::find_if(maps.begin(), maps.end(),
        [&index](const auto& map)
        {
            return map != nullptr && map->getIndex() == index;
        });

    if(it == maps.end())
    {
        // なければ作る
        auto map = make_unique<MapData>();
        map->setIndex(index);

        auto mapPtr = map.get();

        // mapsに追加
        maps.insert(maps.begin(), move(map));

        // プールするサイズを超えたら、最後を削除
        if(maps.size() > poolMapNum)
        {
            // GameObjectを破棄
            Destroy(maps.back()->getGameObject());

            // プールから削除
            maps.pop_back();
        }

        // ロードしてマップルートに登録
        loadAndRegister(mapPtr);
//        std::thread createMapThread(&MainGame::loadAndRegister, this, mapPtr);
//        createMapThread.detach();
    }
    else
    {
        // 見つかった要素を先頭に持ってくる
        std::rotate(maps.begin(), it, std::next(it));
    }
}


void MainGame::loadAndRegister(MapData* map)
{
    // ロードする
    auto mapObj = map->load(u8"resource/map_data.txt");

    // インデクスに応じたローカル座標を設定
    auto localPos = indexToLocalPos(map->getIndex());
    mapObj->transform->localPosition = localPos;

    // マップルートを親に設定
    Transform::SetParent(move(mapObj), mapRoot->transform);
}


void MainGame::registerMapAll()
{
    while(registerPool.size() > 0)
    {
        registerMtx.lock();
        Transform::SetParent(move(registerPool.back()), mapRoot->transform);
        registerPool.pop_back();
        registerMtx.unlock();
    }
}