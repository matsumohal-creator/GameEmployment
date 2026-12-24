#include "EffekseerEffect.h"
#include "EffekseerForDXLib.h"

EffekseerEffect::EffekseerEffect()
    : m_Active(false),
    m_PlayHandle(-1),
    m_Pos(VGet(0.0f, 0.0f, 0.0f)),
    m_Rot(VGet(0.0f, 0.0f, 0.0f)),
    m_TargetPos(nullptr)
{
}

// 指定位置で再生
bool EffekseerEffect::Play(int resourceHandle, VECTOR pos)
{
    m_TargetPos = nullptr;

    // 不正なリソースハンドル
    if (resourceHandle == -1)
        return false;

    // 座標設定
    m_Pos = pos;

	// 回転初期化
    m_Rot = VGet(0.0f, 0.0f, 0.0f);

    // エフェクト再生
    m_PlayHandle = PlayEffekseer3DEffect(resourceHandle);

    // 再生失敗
    if (m_PlayHandle == -1)
    {
        m_Active = false;
        return false;
    }

    // アクティブ化
    m_Active = true;

    // 再生位置設定
    SetPosPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Pos.x, m_Pos.y,m_Pos.z
    );

    return true;
}

// 指定した対象に追従して再生
bool EffekseerEffect::Play(int resourceHandle, VECTOR pos, VECTOR* targetPos)
{
    if (targetPos == nullptr)
        return Play(resourceHandle, pos);

    if (!Play(resourceHandle, pos))
        return false;

    m_TargetPos = targetPos;
    return true;
}

// 更新
void EffekseerEffect::Update()
{
    if (!m_Active)
        return;

    // エフェクトが終了しているか確認
    if (IsEffekseer3DEffectPlaying(m_PlayHandle) == -1)
    {
        m_Active = false;
        m_PlayHandle = -1;
        m_TargetPos = nullptr;
        return;
    }

    // 追従対象がある場合は座標を更新
    if (m_TargetPos != nullptr)
        m_Pos = *m_TargetPos;

    // 再生中なら位置を更新
    SetPosPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Pos.x, m_Pos.y, m_Pos.z
    );

	// 再生中なら回転を更新
    SetRotationPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Rot.x, m_Rot.y, m_Rot.z
    );
}

// 停止
void EffekseerEffect::Stop()
{
    if (m_PlayHandle != -1 && m_Active)
        StopEffekseer3DEffect(m_PlayHandle);

    m_Active = false;
    m_PlayHandle = -1;
    m_TargetPos = nullptr;
}

// 座標変更
void EffekseerEffect::SetPos(VECTOR pos)
{
    m_Pos = pos;
}

// 回転変更
void EffekseerEffect::SetRotation(VECTOR rot)
{
    m_Rot = rot;

    if (!m_Active || m_PlayHandle == -1)
    {
        return;
    }

    SetRotationPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Rot.x, m_Rot.y, m_Rot.z
    );
}

// 再生中か確認
bool EffekseerEffect::IsActive() const
{
    return m_Active;
}
