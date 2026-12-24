#pragma once
#include "../BulletBase.h"
#include "../../Enemy/EnemyBase.h"

class EnemyBase;
class EffekseerEffect;

class BreathBullet : public BulletBase
{
public:
    BreathBullet();
    virtual ~BreathBullet();

    virtual void Start() override;
    virtual void Step() override;
    virtual void Draw() override;

    virtual BulletBase* Clone() override;

private:
    int m_LifeFrame;
    int m_Damage;
	int m_HitInterval; // 攻撃判定の間隔を表す変数
    int m_DelayFrame;  // 攻撃開始までのディレイ
    int m_AttackFrame; // ダメージ判定の残り時間
    bool m_IsAttacking;// 攻撃開始済みか

    // 台形の攻撃範囲
    float m_NearWidth;
    float m_FarWidth;
    float m_AttackDepth;
    float m_AttackHeight;

private:
    // 指定座標が台形の攻撃範囲内にあるか
    bool IsInsideTrapezoid(VECTOR targetPos) const;

private:
    EffekseerEffect* m_Effect = nullptr;
    void StopEffect();
};