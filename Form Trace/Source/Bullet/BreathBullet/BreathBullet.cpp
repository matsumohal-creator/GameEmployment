#include "BreathBullet.h"
#include "../../Player/PlayerManager.h"
#include "../../Player/Player.h"
#include "../../Enemy/EnemyBase.h"
#include "../../Enemy/EnemyManager.h"
#include "../../Effect/EffekseerManager.h"
#include "../../Effect/EffekseerEffect.h"

BreathBullet::BreathBullet()
{
    m_LifeFrame = 240;
    m_Damage = 4;
    m_HitInterval = 0;
    m_DelayFrame = 90;
    m_AttackFrame = 130;
    m_IsAttacking = false;

    // 台形の攻撃範囲
    m_NearWidth = 3.0f;
    m_FarWidth = 7.0f;
    m_AttackDepth = 13.5f;
    m_AttackHeight = 3.0f;

    m_Effect = nullptr;
}

BreathBullet::~BreathBullet()
{
    StopEffect();
}

void BreathBullet::Start()
{
    BulletBase::Start();

    m_HitInterval = 0;
    m_DelayFrame = 90;
    m_AttackFrame = 130;
    m_IsAttacking = false;
    m_Effect = nullptr;

    EffekseerManager* effectManager = EffekseerManager::GetInstance();

    if (effectManager)
    {
        m_Effect = effectManager->PlayEffect(EffekseerEffectType::Breath, m_Pos);

        if (m_Effect)
        {
            VECTOR effectRot = m_Rot;

            effectRot.y += DX_PI_F;

            m_Effect->SetRotation(effectRot);
        }
    }
}

void BreathBullet::Step()
{
    // 攻撃準備中
    if (!m_IsAttacking)
    {
        m_DelayFrame--;

        if (m_DelayFrame <= 0)
        {
            m_IsAttacking = true;
        }

        return;
    }

    // ダメージ間隔が終了した場合に判定
    if (m_HitInterval <= 0)
    {
        // 敵が発射した場合：プレイヤーを攻撃
        if (m_Owner == OWNER_ENEMY)
        {
            PlayerManager* playerManager = PlayerManager::GetInstance();

            if (playerManager)
            {
                Player* player = playerManager->GetPlayer();

                if (player && !player->IsDead())
                {
                    VECTOR playerPos = player->GetPos();
                    playerPos.y += 1.0f;

                    if (IsInsideTrapezoid(playerPos))
                    {
                        player->TakeDamage(m_Damage);
                        m_HitInterval = 5;
                    }
                }
            }
        }
        // プレイヤーが発射した場合：敵を攻撃
        else if (m_Owner == OWNER_PLAYER)
        {
            EnemyManager* enemyManager = EnemyManager::GetInstance();

            if (enemyManager)
            {
                for (EnemyBase* enemy :
                    enemyManager->GetEnemyList())
                {
                    if (!enemy || enemy->IsDead())
                    {
                        continue;
                    }

                    VECTOR enemyPos = enemy->GetCenterPos();

                    if (IsInsideTrapezoid(enemyPos))
                    {
                        enemy->TakeDamage(m_Damage);
                        m_HitInterval = 5;
                    }
                }
            }
        }
    }

    if (m_HitInterval > 0)
    {
        m_HitInterval--;
    }

    m_LifeFrame--;

    // 攻撃時間を減らす
    m_AttackFrame--;

    // 攻撃終了
    if (m_AttackFrame <= 0)
    {
        Destroy();
    }

    if (IsDead())
    {
        StopEffect();
    }
}

void BreathBullet::Draw()
{
}

BulletBase* BreathBullet::Clone()
{
    return new BreathBullet(*this);
}

bool BreathBullet::IsInsideTrapezoid(VECTOR targetPos) const
{
    // 攻撃対象とブレスの位置の差
    VECTOR diff = VSub(targetPos, m_Pos);

    // ブレスの向き
    float sinRot = sinf(m_Rot.y);
    float cosRot = cosf(m_Rot.y);

    // 前後方向の距離
    float forwardDistance =
        diff.x * sinRot +
        diff.z * cosRot;

    // 左右方向の距離
    float sideDistance =
        diff.x * cosRot -
        diff.z * sinRot;

    // 前後方向の範囲外
    if (forwardDistance < 0.0f ||
        forwardDistance > m_AttackDepth)
    {
        return false;
    }

    // 高さ方向の範囲外
    if (fabsf(diff.y) > m_AttackHeight * 0.5f)
    {
        return false;
    }

    // 手前から先端に向かって幅を広げる
    float rate = forwardDistance / m_AttackDepth;

    float halfWidth =
        (m_NearWidth * 0.5f) +
        ((m_FarWidth - m_NearWidth) * 0.5f * rate);

    // 左右方向の範囲判定
    if (fabsf(sideDistance) > halfWidth)
    {
        return false;
    }

    return true;
}

void BreathBullet::StopEffect()
{
    if (m_Effect)
    {
        m_Effect->Stop();
        m_Effect = nullptr;
    }
}