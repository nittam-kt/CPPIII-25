#include "MapData.h"

#include <fstream>
#include <UniDx/PrimitiveRenderer.h>
#include <UniDx/GltfModel.h>

#include "Coin.h"

using namespace std;
using namespace UniDx;


char MapData::getData(int x, int y) const
{
    return data[y][x];
}


int MapData::getHeight() const
{
    return int(data.size());
}


int MapData::getWidth() const
{
    return int(data[0].size());
}


std::unique_ptr<UniDx::GameObject> MapData::load(std::u8string_view filename)
{
    auto start = std::chrono::system_clock::now();

    std::ifstream file(reinterpret_cast<const char*>(filename.data()));
    if(!file) {
        return nullptr; // ファイルが開けなかった
    }

    data.clear();

    std::string line;
    while(std::getline(file, line))
    {
        if(!line.empty())
        {
            data.push_back(line);
        }
    }

    // マップを構成する GameObject を作成して返す
    auto map = createMap();

    auto end = std::chrono::system_clock::now(); // 終了時刻を記録

    // 処理時間を計算（ミリ秒に変換）
    std::chrono::milliseconds elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    wostringstream ss;
    ss << L"マップ読み込み時間：" << elapsed.count() << L"\n";
    OutputDebugStringW(ss.str().c_str());

    return map;
}


std::unique_ptr<UniDx::GameObject> MapData::createMap()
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
    floor->transform->localScale = Vector3(getWidth() * 2.0f, 2.0f, getHeight() * 2.0f);
    floor->transform->localPosition = Vector3(0, -1.0f, 0);

    // 親をマップにする
    Transform::SetParent(move(floor), map->transform);

    // 壁
    for(int i = 0; i < getHeight(); i++)
    {
        for(int j = getWidth() - 1; j >= 0; j--)
        {
            switch(data[i][j])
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
                wall->transform->localScale = Vector3(2, 2, 2);
                wall->transform->localPosition =
                    Vector3(j * 2 - getWidth() + 1.0f,
                        1.0f,
                        i * 2 - getHeight() + 1.0f);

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

                coin->transform->localPosition = Vector3(j * 2 - getWidth() + 1.0f, 1.0f, i * 2 - getHeight() + 1.0f);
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

                enemy->transform->localPosition = Vector3(j * 2 - getWidth() + 1.0f, 1.0f, i * 2 - getHeight() + 1.0f);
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

    mapObject = map.get();

    return map;
}
