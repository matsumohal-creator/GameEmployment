#include "FireBallBullet.h"
#include "../../Player/Player.h"
#include "../../Player/PlayerManager.h"
#include "../../Enemy/EnemyBase.h"
#include "../../Enemy/EnemyManager.h"
#include <cfloat>

FireBallBullet::FireBallBullet()
{
	m_LifeFrame = 180;
	m_Damage = 10;

	// ホーミング設定
	m_HomingFrame = 0;
	m_HomingDuration = 45;
	m_HomingStrength = 0.06f;
}

FireBallBullet::~FireBallBullet()
{

}

void FireBallBullet::Start()
{
	BulletBase::Start();

	// クローン時に追尾状態をリセット
	m_HomingFrame = 0;
}

void FireBallBullet::Step()
{
	// 追尾処理
	if (m_HomingFrame < m_HomingDuration)
	{
		UpdateHoming();
		m_HomingFrame++;
	}

	// 移動
	m_Pos = VAdd(m_Pos, m_Move);

	// 当たり判定
	CheckHitEnemy();
	CheckHitPlayer();

	// 寿命の減少
	m_LifeFrame--;

	if (m_LifeFrame <= 0)
	{
		Destroy();
	}
}

void FireBallBullet::Draw()
{
	DrawSphere3D(
		m_Pos,
		0.25f,
		8,
		GetColor(255, 100, 0),
		GetColor(255, 100, 0),
		TRUE
	);
}

void FireBallBullet::OnHitEnemy(EnemyBase* enemy)
{
	if (!enemy) return;
	enemy->TakeDamage(m_Damage);
}

void FireBallBullet::OnHitPlayer(Player* player)
{
	if (!player) return;
	player->TakeDamage(m_Damage);
}

BulletBase* FireBallBullet::Clone()
{
	return new FireBallBullet(*this);
}

void FireBallBullet::UpdateHoming()
{
    VECTOR targetPos = VGet(0.0f, 0.0f, 0.0f);
    bool hasTarget = false;

    // プレイヤーが発射した弾の場合、最も近い敵を探す
    if (m_Owner == OWNER_PLAYER)
    {
        EnemyManager* enemyManager = EnemyManager::GetInstance();

        if (enemyManager)
        {
            float nearestDistance = FLT_MAX;

            for (EnemyBase* enemy : enemyManager->GetEnemyList())
            {
                if (!enemy || enemy->IsDead())
                {
                    continue;
                }

                VECTOR enemyPos = enemy->GetCenterPos();

                float distance = VSize(
                    VSub(enemyPos, m_Pos)
                );

                if (distance < nearestDistance)
                {
                    nearestDistance = distance;
                    targetPos = enemyPos;
                    hasTarget = true;
                }
            }
        }
    }
    // 敵が発射した弾の場合、プレイヤーを探す
    else if (m_Owner == OWNER_ENEMY)
    {
        PlayerManager* playerManager = PlayerManager::GetInstance();

        if (playerManager)
        {
            Player* player = playerManager->GetPlayer();

            if (player && !player->IsDead())
            {
                targetPos = player->GetPos();
                targetPos.y += 1.0f;
                hasTarget = true;
            }
        }
    }

    // 追尾対象が存在しない場合は直進
    if (!hasTarget)
    {
        return;
    }

    // 現在の移動方向
    float speed = VSize(m_Move);

    if (speed <= 0.0001f)
    {
        return;
    }

    VECTOR currentDir = VNorm(m_Move);

    // ターゲットへの方向
    VECTOR targetDir = VNorm(
        VSub(targetPos, m_Pos)
    );

    // 現在の方向とターゲット方向を混ぜる
    VECTOR newDir = VAdd(
        VScale(currentDir, 1.0f - m_HomingStrength),
        VScale(targetDir, m_HomingStrength)
    );

    // 正規化して元の弾速を維持
    newDir = VNorm(newDir);

    m_Move = VScale(newDir, speed);
}
