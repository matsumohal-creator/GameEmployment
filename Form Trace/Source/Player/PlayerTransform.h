#pragma once
#include <vector>
#include <initializer_list>
#include "../Attack/AttackController.h"

class Player;
class EnemyBase;

class PlayerTransform
{
public:
    PlayerTransform(Player* player);

    void Transform(EnemyBase* enemy);
    void ReleaseTransform();

    void StartLightAttack();
    void StartHeavyAttack();

    void UpdateAttack();
    void UpdateTransform();
    bool IsTransform() const { return m_IsTransform; }
    bool IsTransforming() const { return m_IsTransforming; }

	// UŒ‚’†‚©
    bool IsAttack() const
    {
        return m_AttackController.IsAttack();
    }

    // UŒ‚’†‚É‰ñ”ğ‰Â”\‚©
    bool CanDodge() const
    {
        return m_AttackController.CanDodge();
    }

    // UŒ‚‚ğƒLƒƒƒ“ƒZƒ‹
    void CancelAttack()
    {
        m_AttackController.CancelAttack();
    }

    AttackType GetAttackType() const
    {
        return m_AttackController.GetAttackType();
    }

    int GetAttackFrame() const
    {
        return m_AttackController.GetAttackFrame();
    }

    int GetAttackTotalFrame() const
    {
        return m_AttackController.GetAttackTotalFrame();
    }

    // Œ»İ‚ÌUŒ‚ƒf[ƒ^‚ğæ“¾
    const AttackData& GetAttackData() const
    {
        return m_AttackController.GetAttackData();
    }

	// UŒ‚–¼‚ğæ“¾‚·‚éŠÖ”
    const char* GetLightAttackName() const;
    const char* GetHeavyAttackName() const;

private:
    void CheckAttackHit();
    void CheckMeleeAttackHit();
    void CheckBlueFireBallAttackHit();
    void CheckBlueBreathAttackHit();

    void AttackEnemy(
        float range,
        float dotLimit,
        int damage);

    void ApplyTransform();
    void ApplyReleaseTransform();
private:
    Player* m_Player;

    // •Ïgó‘Ô
    bool m_IsTransform;
    EnemyBase* m_TransformEnemy;
    // •Ïg‰‰o
    bool m_IsTransforming = false;
    bool m_IsReleasing = false;
    int m_TransformFrame = 0;
    static constexpr int TRANSFORM_DELAY = 40;

    // UŒ‚ŠÇ—
    AttackController m_AttackController;
};