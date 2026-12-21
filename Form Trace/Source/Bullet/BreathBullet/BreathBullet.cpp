#include "BreathBullet.h"
#include "../../Player/PlayerManager.h"
#include "../../Player/Player.h"
#include "../../Enemy/EnemyBase.h"
#include "../../Enemy/EnemyManager.h"

BreathBullet::BreathBullet()
{
    m_LifeFrame = 60;
    m_Damage = 4;
    m_HitInterval = 0;

    // 台形の攻撃範囲
    m_NearWidth = 1.5f;
    m_FarWidth = 4.0f;
    m_AttackDepth = 4.5f;
    m_AttackHeight = 2.0f;
}

BreathBullet::~BreathBullet()
{
}

void BreathBullet::Start()
{
    BulletBase::Start();

    m_HitInterval = 0;
}

void BreathBullet::Step()
{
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

    if (m_LifeFrame <= 0)
    {
        Destroy();
    }
}

void BreathBullet::Draw()
{
    // ブレスの向き
    float sinRot = sinf(m_Rot.y);
    float cosRot = cosf(m_Rot.y);

    // 台形の手前側・奥側の半幅
    float nearHalf = m_NearWidth * 0.5f;
    float farHalf = m_FarWidth * 0.5f;

    // 高さ
    float bottomY = m_Pos.y - m_AttackHeight * 0.5f;
    float topY = m_Pos.y + m_AttackHeight * 0.5f;

    // 指定した前後距離・左右距離から座標を取得
    auto GetPoint = [&](float forward, float side, float y)
        {
            return VGet(
                m_Pos.x + sinRot * forward + cosRot * side,
                y,
                m_Pos.z + cosRot * forward - sinRot * side
            );
        };

    // 手前側の四隅
    VECTOR nearLeftBottom =
        GetPoint(0.0f, -nearHalf, bottomY);
    VECTOR nearRightBottom =
        GetPoint(0.0f, nearHalf, bottomY);

    VECTOR nearLeftTop =
        GetPoint(0.0f, -nearHalf, topY);
    VECTOR nearRightTop =
        GetPoint(0.0f, nearHalf, topY);

    // 奥側の四隅
    VECTOR farLeftBottom =
        GetPoint(m_AttackDepth, -farHalf, bottomY);
    VECTOR farRightBottom =
        GetPoint(m_AttackDepth, farHalf, bottomY);

    VECTOR farLeftTop =
        GetPoint(m_AttackDepth, -farHalf, topY);
    VECTOR farRightTop =
        GetPoint(m_AttackDepth, farHalf, topY);

    unsigned int color = GetColor(0, 255, 255);

    // 下側の台形
    DrawLine3D(nearLeftBottom, nearRightBottom, color);
    DrawLine3D(nearRightBottom, farRightBottom, color);
    DrawLine3D(farRightBottom, farLeftBottom, color);
    DrawLine3D(farLeftBottom, nearLeftBottom, color);

    // 上側の台形
    DrawLine3D(nearLeftTop, nearRightTop, color);
    DrawLine3D(nearRightTop, farRightTop, color);
    DrawLine3D(farRightTop, farLeftTop, color);
    DrawLine3D(farLeftTop, nearLeftTop, color);

    // 上下をつなぐ縦の辺
    DrawLine3D(nearLeftBottom, nearLeftTop, color);
    DrawLine3D(nearRightBottom, nearRightTop, color);
    DrawLine3D(farLeftBottom, farLeftTop, color);
    DrawLine3D(farRightBottom, farRightTop, color);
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