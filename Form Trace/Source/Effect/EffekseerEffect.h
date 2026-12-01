#pragma once
#include "DxLib.h"

// Effekseerエフェクト1つ分の管理クラス
class EffekseerEffect
{
public:
    EffekseerEffect();
    ~EffekseerEffect() = default;

public:
    // 再生
    bool Play(int resourceHandle, VECTOR pos);

    // 更新
    void Update();

    // 停止
    void Stop();

    // 座標変更
    void SetPos(VECTOR pos);

    // 再生中か確認
    bool IsActive() const;

private:
    bool m_Active;       // アクティブ状態
    int m_PlayHandle;    // 再生ハンドル
    VECTOR m_Pos;        // 座標
};