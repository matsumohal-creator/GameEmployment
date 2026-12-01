#include "EffekseerEffect.h"
#include "EffekseerForDXLib.h"

EffekseerEffect::EffekseerEffect()
    : m_Active(false),
    m_PlayHandle(-1),
    m_Pos(VGet(0.0f, 0.0f, 0.0f))
{
}

// 再生
bool EffekseerEffect::Play(int resourceHandle, VECTOR pos)
{
    printfDx("[EffekseerEffect] Play開始 ResourceHandle=%d\n", resourceHandle);

    // 不正なリソースハンドル
    if (resourceHandle == -1)
    {
        return false;
    }

    // 座標設定
    m_Pos = pos;

    // エフェクト再生
    m_PlayHandle = PlayEffekseer3DEffect(resourceHandle);

    printfDx(
        "[EffekseerEffect] PlayEffekseer3DEffect Handle=%d\n",
        m_PlayHandle
    );

    // 再生失敗
    if (m_PlayHandle == -1)
    {
        m_Active = false;
        printfDx("[EffekseerEffect] 再生ハンドル取得失敗\n");
        return false;
    }

    // アクティブ化
    m_Active = true;

    // 再生位置設定
    SetPosPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Pos.x,
        m_Pos.y,
        m_Pos.z
    );

    printfDx("[EffekseerEffect] 再生開始成功\n");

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
        return;
    }

    // 再生中なら位置を更新
    SetPosPlayingEffekseer3DEffect(
        m_PlayHandle,
        m_Pos.x,
        m_Pos.y,
        m_Pos.z
    );
}

// 停止
void EffekseerEffect::Stop()
{
    if (m_PlayHandle != -1)
    {
        if (m_Active)
        {
            StopEffekseer3DEffect(m_PlayHandle);
        }
    }

    m_Active = false;
    m_PlayHandle = -1;
}

// 座標変更
void EffekseerEffect::SetPos(VECTOR pos)
{
    m_Pos = pos;
}

// 再生中か確認
bool EffekseerEffect::IsActive() const
{
    return m_Active;
}
