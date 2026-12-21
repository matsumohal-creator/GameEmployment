#pragma once
#include "../BulletBase.h"
#include "../../Enemy/EnemyBase.h"

class EnemyBase;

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
	int m_HitInterval; // UŒ‚”»’è‚ÌŠÔŠu‚ğ•\‚·•Ï”

    // ‘äŒ`‚ÌUŒ‚”ÍˆÍ
    float m_NearWidth;
    float m_FarWidth;
    float m_AttackDepth;
    float m_AttackHeight;

private:
    // w’èÀ•W‚ª‘äŒ`‚ÌUŒ‚”ÍˆÍ“à‚É‚ ‚é‚©
    bool IsInsideTrapezoid(VECTOR targetPos) const;
};