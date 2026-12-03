#pragma once
#include "DxLib.h"
#include "EffekseerEffectParam.h"
#include <vector>

class EffekseerEffect;

class EffekseerManager
{
public:
    // シングルトン
    static void CreateInstance();
    static EffekseerManager* GetInstance();
    static void DeleteInstance();

public:
    // エフェクトデータのロード
    bool Load();

    // エフェクト再生
    EffekseerEffect* PlayEffect(
        EffekseerEffectType type,
        VECTOR pos,
        VECTOR* targetPos = nullptr
    );

    // エフェクトの更新
    void Update();

    // エフェクトの描画
    void Draw();

    // 再生中エフェクトを全て停止
    void Clear();

    // シーン終了時の処理
    void Fin();

private:
    EffekseerManager() = default;
    ~EffekseerManager();

    EffekseerManager(const EffekseerManager&) = delete;
    EffekseerManager& operator=(const EffekseerManager&) = delete;

private:
    static EffekseerManager* m_Instance;

    // エフェクトのリソースハンドル
    std::vector<int> m_EffectHandles;

    // 個々のエフェクト管理
    std::vector<EffekseerEffect*> m_Effects;

    // ロード済みか
    bool m_Loaded = false;

    // 現在ロードしているエフェクト数
    int m_LoadedEffectCount = 0;
};
