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


using namespace std;
using namespace UniDx;

// グローバル変数としてのマップ
unique_ptr<UniDx::GameObject> mapObj;

namespace
{
    constexpr const char* map_[] = {
        "#############",
        "#..E.....C..#",
        "#...C..E....#",
        "#.C.E....C..#",
        "#.......E.C.#",
        "#.C....E....#",
        "#.......C...#",
        "#.E..C...E..#",
        "#..C....C...#",
        "#...........#",
        "#############"
    };
    constexpr int mapWidth = 13;
    constexpr int mapHeight = sizeof(map_) / sizeof(map_[0]);
}


void createMap()
{
    // マテリアルの作成
    auto wallMat = std::make_shared<Material>();
    auto floorMat = std::make_shared<Material>();
    auto coinMat = std::make_shared<Material>();

    // シェーダを指定してコンパイル
    wallMat->shader->compile<VertexPNT>(u8"resource/AlbedoShadeSpec.hlsl");
    floorMat->shader->compile<VertexPNT>(u8"resource/AlbedoShadeSpec.hlsl");
    floorMat->color = Color(0.85f, 0.8f, 0.85f);
    coinMat->shader->compile<VertexPN>(u8"resource/ShadeSpec.hlsl");
    coinMat->color = Color(1.0f, 0.9f, 0.1f);

    // 床テクスチャ作成
    auto floorTex = std::make_shared<Texture>();
    floorTex->Load(u8"resource/floor.png");
    floorMat->AddTexture(std::move(floorTex));

    // 壁テクスチャ作成
    auto wallTex = std::make_shared<Texture>();
    wallTex->Load(u8"resource/wall.png");
    wallMat->AddTexture(std::move(wallTex));

    // 敵テクスチャ作成
    auto enemyTex = std::make_shared<Texture>();
    enemyTex->Load(u8"Resource/Pumpkin-Universal_A_Alb.png");

    // マップ作成
    auto map = make_unique<GameObject>();

    // 床
    auto rb = make_unique<Rigidbody>();
    rb->gravityScale = 0;
    rb->mass = numeric_limits<float>::infinity();
    auto floor = make_unique<GameObject>(u8"床",
        CubeRenderer::create<VertexPNT>(floorMat),
        move(rb),
        make_unique<AABBCollider>());
    floor->transform->localScale = Vector3(mapWidth * 2, 2, mapHeight * 2);
    floor->transform->localPosition = Vector3(0, -1.0f, 0);

    // 親をマップにする
    Transform::SetParent(move(floor), map->transform);

    // 壁
    for(int i = 0; i < mapHeight; i++)
    {
        for(int j = mapWidth - 1; j >= 0; j--)
        {
            switch(map_[i][j])
            {
            case '#':
            {
                rb = make_unique<Rigidbody>();
                rb->gravityScale = 0;
                rb->mass = numeric_limits<float>::infinity();
                auto wall = make_unique<GameObject>(u8"壁",
                    CubeRenderer::create<VertexPNT>(wallMat),
                    move(rb),
                    make_unique<AABBCollider>());
                wall->transform->localScale = Vector3(2, 1, 2);
                wall->transform->localPosition = Vector3(j * 2 - mapWidth + 1.0f, 0.5f, i * 2 - mapHeight + 1.0f);

                // 親をマップにする
                Transform::SetParent(move(wall), map->transform);
            }
                break;
            case 'C':
            {
                rb = make_unique<Rigidbody>();
                rb->gravityScale = 0;

                // コインオブジェクトを作成
                auto coin = make_unique<GameObject>(u8"Coin",
                    make_unique<GltfModel>(),
                    move(rb),
                    make_unique<SphereCollider>(Vector3(0, -0.1f, 0), 0.4f),
                    make_unique<Coin>()
                );
                auto model = coin->GetComponent<GltfModel>();
                model->Load<VertexPN>(
                    u8"resource/coin.glb",
                    coinMat);

                coin->transform->localPosition = Vector3(j * 2 - mapWidth + 1.0f, 1.0f, i * 2 - mapHeight + 1.0f);
                coin->transform->localScale = Vector3(3, 3, 3);

                // コインの親をマップにする
                Transform::SetParent(move(coin), map->transform);
            }
                break;
            case 'E':
            {
                // 敵オブジェクトを作成
                auto enemy = make_unique<GameObject>(u8"敵",
                    make_unique<GltfModel>(),
                    make_unique<Rigidbody>(),
                    make_unique<SphereCollider>(Vector3(0, 0.4f, 0), 1.2f)
                );
                auto model = enemy->GetComponent<GltfModel>();
                model->Load<VertexPNT>(
                    u8"Resource/Pumpkin-carved-lit-a.glb",
                    u8"Resource/AlbedoShade.hlsl",
                    enemyTex);

                enemy->transform->localPosition = Vector3(j * 2 - mapWidth + 1.0f, 1.0f, i * 2 - mapHeight + 1.0f);
                enemy->transform->localScale = Vector3(3, 3, 3);

                // 敵の親をマップにする
                Transform::SetParent(move(enemy), map->transform);
            }
                break;
            default:
                break;
            }
        }
    }

    mapObj = move(map);
}


unique_ptr<UniDx::Scene> MainGame::CreateScene()
{
    auto start = std::chrono::system_clock::now(); // 開始時刻を記録

//    std::thread createMapThread(createMap);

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

    // -- マップデータ --
    auto preMapLoad = std::chrono::system_clock::now(); // マップデータ読み込み待ち前の時間

    createMap();

    auto end = std::chrono::system_clock::now(); // 終了時刻を記録

    // 処理時間を計算（ミリ秒に変換）
    std::chrono::milliseconds elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::chrono::milliseconds waitMapTime = std::chrono::duration_cast<std::chrono::milliseconds>(end - preMapLoad);

    wostringstream ss;
    ss << L"合計時間：" << elapsed.count() << L" createMap待ち時間:" << waitMapTime.count() << L"\n";
    OutputDebugStringW(ss.str().c_str());

    // シーンを作って戻す
    return make_unique<Scene>(

        make_unique<GameObject>(u8"オブジェクトルート",
            move(playerObj),
            move(emma),
            move(mapObj)
        ),

        move(light),

        make_unique<GameObject>(u8"カメラルート", Vector3(0, 3, -5),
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


MainGame::~MainGame()
{
}


void MainGame::AddScore(int n)
{
    score += n;
    scoreTextMesh->text = ToString(score);
}
