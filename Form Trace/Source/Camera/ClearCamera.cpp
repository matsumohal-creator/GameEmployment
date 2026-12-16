#include "ClearCamera.h"
#include "../Enemy/EnemyBase.h"

// コンストラクタ
ClearCamera::ClearCamera() : CameraBase()
{
    m_TargetEnemy = nullptr;
    m_IsCameraInitialized = false;

    // 敵の斜め上から撮影する位置
    m_CameraOffset = VGet(4.0f, 2.5f, -5.0f);
}

// デストラクタ
ClearCamera::~ClearCamera()
{
    Fin();
}

void ClearCamera::Init()
{
}

void ClearCamera::Load()
{
}

void ClearCamera::Start()
{
    // クリア演出用カメラのクリップ設定
    SetCameraNearFar(0.01f, 1000.0f);

    // 上方向
    m_UpVec = VGet(0.0f, 1.0f, 0.0f);

    m_IsCameraInitialized = false;
}

void ClearCamera::Step()
{
    // クリア演出中は操作しない
}

void ClearCamera::Update()
{
    if (!m_TargetEnemy)
    {
        return;
    }

    // 敵の中心位置を注視点にする
    VECTOR targetPos = m_TargetEnemy->GetCenterPos();

    // カメラ位置を計算
    VECTOR cameraPos = VAdd(targetPos, m_CameraOffset);

    if (!m_IsCameraInitialized)
    {
        // 初回は撮影位置へ直接移動
        m_Pos = cameraPos;
        m_Target = targetPos;

        m_IsCameraInitialized = true;
    }
    else
    {
        // 敵の移動に合わせて追従
        m_Pos = cameraPos;
        m_Target = targetPos;
    }
}

void ClearCamera::Draw()
{
}

void ClearCamera::Fin()
{
    m_TargetEnemy = nullptr;
}

// 撮影対象を設定
void ClearCamera::SetTargetEnemy(EnemyBase* enemy)
{
    m_TargetEnemy = enemy;
    m_IsCameraInitialized = false;
}