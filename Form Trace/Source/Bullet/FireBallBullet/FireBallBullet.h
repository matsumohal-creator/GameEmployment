#pragma once
#include "../BulletBase.h"

class Player;
class EnemyBase;
class EffekseerEffect;

class FireBallBullet : public BulletBase
{
public:
    FireBallBullet();
    virtual ~FireBallBullet();

public:
    virtual void Start() override;
    virtual void Step() override;
    virtual void Draw() override;

    virtual void OnHitEnemy(EnemyBase* enemy) override;
    virtual void OnHitPlayer(Player* player) override;

    virtual BulletBase* Clone() override;

private:
    int m_LifeFrame;
    int m_Damage;

    // ホーミング設定
    int m_HomingFrame;       // 現在の追尾経過フレーム
    int m_HomingDuration;    // 追尾する時間
    float m_HomingStrength;  // 方向転換の強さ

private:
    // ホーミング処理
    void UpdateHoming();

private:
	// エフェクト関連
    EffekseerEffect* m_Effect = nullptr;
    void StopEffect();
};