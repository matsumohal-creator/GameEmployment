#pragma once
#include "CameraBase.h"

class EnemyBase;

// クエストクリア演出用カメラ
class ClearCamera : public CameraBase
{
public:
    ClearCamera();
    ~ClearCamera();

public:
    void Init() override;
    void Load() override;
    void Start() override;
    void Step() override;
    void Update() override;
    void Draw() override;
    void Fin() override;

public:
    // 撮影対象となる敵を設定
    void SetTargetEnemy(EnemyBase* enemy);

private:
    EnemyBase* m_TargetEnemy;

    // 敵から見たカメラの相対位置
    VECTOR m_CameraOffset;

	// カメラが初期化済みかどうかのフラグ
    bool m_IsCameraInitialized;
};