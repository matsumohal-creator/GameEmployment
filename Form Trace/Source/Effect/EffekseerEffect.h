#pragma once
#include "DxLib.h"

// Effekseerエフェクト1つ分の管理クラス
class EffekseerEffect
{
public:
    EffekseerEffect();
    ~EffekseerEffect() = default;

public:
    // 指定位置で再生
    bool Play(int resourceHandle, VECTOR pos);

    // 指定した対象に追従して再生
    bool Play(int resourceHandle, VECTOR pos, VECTOR* targetPos);

    // 更新
    void Update();

    // 停止
    void Stop();

    // 座標変更
    void SetPos(VECTOR pos);

	// 回転変更
    void SetRotation(VECTOR rot);

    // 再生中か確認
    bool IsActive() const;

private:
    bool m_Active;       // アクティブ状態
    int m_PlayHandle;    // 再生ハンドル
    VECTOR m_Pos;        // 座標
	VECTOR m_Rot;        // 回転
    VECTOR* m_TargetPos; // 追従対象の座標
};