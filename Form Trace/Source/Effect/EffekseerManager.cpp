#include "EffekseerManager.h"
#include "EffekseerEffect.h"
#include "EffekseerForDXLib.h"
#include <memory>

// シングルトン
EffekseerManager* EffekseerManager::m_Instance = nullptr;

// コンストラクタ
// CreateInstance() から呼び出す
// デストラクタ
EffekseerManager::~EffekseerManager()
{
    Fin();
}

// インスタンス生成
void EffekseerManager::CreateInstance()
{
    if (!m_Instance)
    {
        m_Instance = new EffekseerManager();
    }
}

// インスタンス取得
EffekseerManager* EffekseerManager::GetInstance()
{
    return m_Instance;
}

// インスタンス削除
void EffekseerManager::DeleteInstance()
{
    delete m_Instance;
    m_Instance = nullptr;
}

// エフェクトデータロード
bool EffekseerManager::Load()
{
    // 二重ロード防止
    if (m_Loaded)
    {
        return true;
    }

    // エフェクトファイルパス
    const char* PATH[] =
    {
        "Data/Effect/HitLight.efkefc",
        "Data/Effect/HitHeavy.efkefc",
        "Data/Effect/TransformSmoke.efkefc",
        "Data/Effect/FireBall.efkefc",
        "Data/Effect/Breath.efkefc",
    };

    const int PATH_COUNT = sizeof(PATH) / sizeof(PATH[0]);

    m_EffectHandles.clear();
    m_LoadedEffectCount = 0;

    // エフェクトデータをロード
    for (int i = 0; i < PATH_COUNT; ++i)
    {
        int handle = LoadEffekseerEffect(PATH[i]);

        if (handle == -1)
        {
            printfDx("Effekseer Load Failed: %s\n", PATH[i]);

            // 読み込み失敗したエフェクトは無効値を登録
            m_EffectHandles.push_back(-1);
            continue;
        }

        m_EffectHandles.push_back(handle);
        m_LoadedEffectCount++;
    }

    // 一つでも読み込めていれば利用可能
    m_Loaded = (m_LoadedEffectCount > 0);

    return m_Loaded;
}

// エフェクト再生
EffekseerEffect* EffekseerManager::PlayEffect(EffekseerEffectType type, VECTOR pos, VECTOR* targetPos)
{
    // ロードされていない場合は再生しない
    if (!m_Loaded)
        return nullptr;

    // エフェクト種類とリソースの対応
    int index = -1;

    switch (type)
    {
    case EffekseerEffectType::HitLight:
        index = 0;
        break;

    case EffekseerEffectType::HitHeavy:
        index = 1;
        break;

    case EffekseerEffectType::TransformSmoke:
        index = 2;
        break;

    case EffekseerEffectType::FireBall:
        index = 3;
        break;

    case EffekseerEffectType::Breath:
        index = 4;
        break;

    default:
        return nullptr;
    }

    // リソースの範囲確認
    if (index < 0 || index >= static_cast<int>(m_EffectHandles.size()))
        return nullptr;

    int resourceHandle = m_EffectHandles[index];

    if (resourceHandle == -1)
        return nullptr;

    // 再生処理をまとめた関数
    auto Play = [&](EffekseerEffect* effect) -> bool
        {
            if (targetPos != nullptr)
            {
                return effect->Play(
                    resourceHandle,
                    pos,
                    targetPos
                );
            }

            return effect->Play(
                resourceHandle,
                pos
            );
        };

    // 未使用のエフェクトを探す
    for (EffekseerEffect* effect : m_Effects)
    {
        if (!effect->IsActive())
        {
            if (Play(effect))
            {
                return effect;
            }
        }
    }

    // 未使用のものがなければ新しく作成
    EffekseerEffect* effect = new EffekseerEffect();

    // 再生成功時のみ配列に追加
    if (effect->Play(resourceHandle, pos, targetPos))
    {
        m_Effects.push_back(effect);
        return effect;
    }

    delete effect;

    return nullptr;
}

// 更新
void EffekseerManager::Update()
{
    if (!m_Loaded)
    {
        return;
    }

    // DXライブラリのカメラとEffekseerのカメラを同期
    Effekseer_Sync3DSetting();

    // 個々のエフェクトを更新
    for (EffekseerEffect* effect : m_Effects)
    {
        effect->Update();
    }

    // Effekseer本体の更新
    UpdateEffekseer3D();
}

// 描画
void EffekseerManager::Draw()
{
    if (!m_Loaded)
    {
        return;
    }

    DrawEffekseer3D();
}

// 再生中エフェクトを全て停止
void EffekseerManager::Clear()
{
    for (EffekseerEffect* effect : m_Effects)
    {
        effect->Stop();
        delete effect;
    }

    m_Effects.clear();
}

// 終了処理
void EffekseerManager::Fin()
{
    // 再生中エフェクトを削除
    Clear();

    // リソース解放
    for (int handle : m_EffectHandles)
    {
        DeleteEffekseerEffect(handle);
    }

    m_EffectHandles.clear();

    m_Loaded = false;
}