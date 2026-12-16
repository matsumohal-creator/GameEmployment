#include "EnemyBase.h"
#include "EnemyManager.h"
#include "../MyMath/MyMath.h"
#include <corecrt_math.h>
#include "../Player/Player.h"
#include "../Player/PlayerManager.h"
#include "../Collision/CollisionAABB.h"
#include "../Collision/CollisionOBB.h"
#include "../StageObject/StageObject.h"
#include "../StageObject/StageObjectManager.h"
#include "../StageObject/Floor/Floor.h"
#include "../StageObject/Block/Block.h"
#include <cfloat>
#include <algorithm>

namespace
{
	// 線分とAABBの交差判定
	bool CheckLineAABB(VECTOR start,VECTOR end,VECTOR center,VECTOR size)
	{
		VECTOR dir = VSub(end, start);

		float minT = 0.0f;
		float maxT = 1.0f;

		float startValues[3] = {
			start.x - center.x,
			start.y - center.y,
			start.z - center.z
		};

		float dirValues[3] = {
			dir.x,
			dir.y,
			dir.z
		};

		float halfSize[3] = {
			size.x * 0.5f,
			size.y * 0.5f,
			size.z * 0.5f
		};

		for (int i = 0; i < 3; i++)
		{
			if (fabsf(dirValues[i]) < 0.000001f)
			{
				if (startValues[i] < -halfSize[i] || startValues[i] > halfSize[i])
				{
					return false;
				}
			}
			else
			{
				float t1 = (-halfSize[i] - startValues[i]) / dirValues[i];

				float t2 = (halfSize[i] - startValues[i]) / dirValues[i];

				if (t1 > t2)
				{
					float temp = t1;
					t1 = t2;
					t2 = temp;
				}

				if (t1 > minT)
				{
					minT = t1;
				}

				if (t2 < maxT)
				{
					maxT = t2;
				}

				if (minT > maxT)
				{
					return false;
				}
			}
		}

		return true;
	}

	// 線分とY軸回転したOBBの交差判定
	bool CheckLineOBB(
		VECTOR start,
		VECTOR end,
		VECTOR center,
		VECTOR size,
		float rotationY)
	{
		float cosY = cosf(rotationY);
		float sinY = sinf(rotationY);

		VECTOR localStart = VSub(start, center);
		VECTOR localEnd = VSub(end, center);

		// ワールド座標からOBBのローカル座標へ変換
		VECTOR convertedStart = VGet(
			cosY * localStart.x - sinY * localStart.z,
			localStart.y,
			sinY * localStart.x + cosY * localStart.z
		);

		VECTOR convertedEnd = VGet(
			cosY * localEnd.x - sinY * localEnd.z,
			localEnd.y,
			sinY * localEnd.x + cosY * localEnd.z
		);

		// ローカル座標では通常のAABBとして判定できる
		return CheckLineAABB(
			convertedStart,
			convertedEnd,
			VGet(0.0f, 0.0f, 0.0f),
			size
		);
	}
}

constexpr float GRAVITY = 0.01f;

EnemyBase::EnemyBase()
{
	m_Handle = 0;
	m_Pos = VGet(0.0f, 0.0f, 0.0f);
	m_Rot = VGet(0.0f, 0.0f, 0.0f);
	m_Scale = VGet(0.0f, 0.0f, 0.0f);
	m_Move = VGet(0.0f, 0.0f, 0.0f);

	m_HP = 0;
	m_MaxHP = 0;
	m_Attack = 0;
	m_IsDead = false;
	m_IsDeathAnimationEnd = false;
	m_IsDeathHidden = false;
	m_DeathHideTimer = 0;
	m_IsGround = false;
	m_EnemyType = 0;

	m_TransformHP = 0;
	m_TransformAttack = 0;

	m_CollisionRadius = 0.5f;
	m_CollisionHeight = 1.0f;
	m_ActionCoolTime = 0;
	m_IsPlayerDetected = false;
	m_Animation = nullptr;

	m_CommonState = ENEMY_IDLE;

	m_ViewDistance = 0.0f;
	m_ViewDotLimit = 0.0f;

	m_EscapeHPRate = 0.0f;
	m_EscapeMinDistance = 0.0f;
	m_EscapeMoveSpeed = 0.0f;
	m_EscapeArrivalDistance = 0.0f;
	m_EscapeHealInterval = 0;
	m_EscapeHealAmount = 0;

	m_EscapeTriggered = false;
	m_EscapeFinished = false;
	m_EscapeTarget = VGet(0.0f, 0.0f, 0.0f);
	m_EscapeTargetSet = false;
	m_EscapeHealFrame = 0;
	m_EscapePath.clear();
	m_EscapePathIndex = 0;
	m_NavigationObstacles.clear();

	m_ChasePath.clear();
	m_ChasePathIndex = 0;
	m_LastChaseTarget = VGet(0.0f, 0.0f, 0.0f);
	m_ChasePathUpdateFrame = 30;
	m_ChasePathValid = false;
	m_ChasePathDestination = VGet(0.0f, 0.0f, 0.0f);
	m_ChasePathDestinationSet = false;

	// 接近目標距離
	m_ChaseApproachDistance = 5.5f;
}

EnemyBase::~EnemyBase()
{
	Fin();
}

void EnemyBase::Update()
{
	// 死亡中の処理
	if (m_IsDead)
	{
		if (m_Animation && !m_IsDeathAnimationEnd)
		{
			// 死亡アニメーションを更新
			m_Animation->Update();

			// アニメーション終了判定
			if (m_Animation->IsEnd())
			{
				m_IsDeathAnimationEnd = true;
				m_DeathHideTimer = DEATH_HIDE_DELAY;
			}
		}
		else if (m_IsDeathAnimationEnd && !m_IsDeathHidden)
		{
			// アニメーション終了後の表示時間をカウント
			if (m_DeathHideTimer > 0)
			{
				m_DeathHideTimer--;
			}

			// タイマー終了
			if (m_DeathHideTimer <= 0)
			{
				m_IsDeathHidden = true;
			}
		}

		// モデルの座標・回転・大きさを更新
		MV1SetPosition(m_Handle, m_Pos);
		MV1SetRotationXYZ(m_Handle, m_Rot);
		MV1SetScale(m_Handle, m_Scale);

		return;
	}

	// 重力を適用
	m_Move.y -= GRAVITY;

	// ステージとの衝突を考慮して移動
	MoveWithCollision();

	MV1SetPosition(m_Handle, m_Pos);
	MV1SetRotationXYZ(m_Handle, m_Rot);
	MV1SetScale(m_Handle, m_Scale);

	if (m_Animation)
	{
		m_Animation->Update();
	}
}

void EnemyBase::Draw()
{
	if (m_IsDeathHidden)
	{
		return;
	}

	MV1DrawModel(m_Handle);

	DrawSphere3D(
		GetCenterPos(),
		m_CollisionRadius,
		16,
		GetColor(255, 0, 0),
		GetColor(255, 0, 0),
		FALSE
	);
}

void EnemyBase::Fin()
{
	MV1DeleteModel(m_Handle);
	delete m_Animation;
	m_Animation = nullptr;
}

void EnemyBase::StartDeath()
{
	m_IsDead = true;

	// 移動を停止
	m_Move = VGet(0.0f, 0.0f, 0.0f);

	// 死亡状態を初期化
	m_IsDeathAnimationEnd = false;
	m_IsDeathHidden = false;
	m_DeathHideTimer = 0;

	// EnemyManagerに撃破を通知
	EnemyManager* enemyManager = EnemyManager::GetInstance();
	
	if (enemyManager)
	{
		enemyManager->NotifyEnemyDefeated(this);
	}

	// 死亡アニメーションを取得
	int deathAnim = m_AnimSet.Get(AnimID::Dead);

	if (m_Animation && deathAnim >= 0)
	{
		// ループなしで死亡アニメーションを再生
		m_Animation->Play(deathAnim, false);
	}
	else
	{
		// 死亡アニメーションが設定されていない場合
		// アニメーションをスキップしてタイマーへ移行
		m_IsDeathAnimationEnd = true;
		m_DeathHideTimer = DEATH_HIDE_DELAY;
	}
}

int EnemyBase::TakeDamage(int damage)
{
	if (m_IsDead || damage <= 0)
	{
		return 0;
	}

	// 実際に減らせるHP分だけダメージを与える
	int actualDamage = damage;

	if (actualDamage > m_HP)
	{
		actualDamage = m_HP;
	}

	m_HP -= actualDamage;

	// ダメージを受けたらプレイヤーを発見する
	if (actualDamage > 0)
	{
		m_IsPlayerDetected = true;
	}

	if (m_HP <= 0)
	{
		m_HP = 0;
		StartDeath();
	}

	// 実際に減ったHPを返す
	return actualDamage;
}

// 敵が死亡しているかを判定する関数
bool EnemyBase::IsDead() const
{
	return m_IsDead;
}

// プレイヤーの視界判定と発見状態の更新
bool EnemyBase::UpdatePlayerDetection(
	float viewDistance,
	float dotLimit)
{
	// 一度発見したら、その状態を維持する
	if (m_IsPlayerDetected)
	{
		return true;
	}

	Player* player =
		PlayerManager::GetInstance()->GetPlayer();

	if (player == nullptr)
	{
		return false;
	}

	// 敵からプレイヤーへの方向
	VECTOR start = VGet(
		m_Pos.x,
		m_Pos.y + m_CollisionHeight * 0.75f,
		m_Pos.z
	);

	VECTOR end = VGet(
		player->GetPos().x,
		player->GetPos().y + 1.0f,
		player->GetPos().z
	);

	VECTOR diff = VSub(end, start);

	// 水平方向の距離
	float distSq =
		diff.x * diff.x +
		diff.z * diff.z;

	if (distSq > viewDistance * viewDistance)
	{
		return false;
	}

	float dist = sqrtf(distSq);

	if (dist <= 0.0001f)
	{
		m_IsPlayerDetected = true;
		return true;
	}

	// 敵が現在向いている方向
	VECTOR forward = VGet(
		-sinf(m_Rot.y),
		0.0f,
		-cosf(m_Rot.y)
	);

	// プレイヤーへの水平方向
	VECTOR toPlayer = VGet(
		diff.x / dist,
		0.0f,
		diff.z / dist
	);

	// 視野角の判定
	float dot =
		forward.x * toPlayer.x +
		forward.z * toPlayer.z;

	if (dot < dotLimit)
	{
		return false;
	}

	// 壁による遮蔽判定
	if (IsBlockedByStage(start, end))
	{
		return false;
	}

	m_IsPlayerDetected = true;

	return true;
}

// 視線がステージオブジェクトに遮られているか
bool EnemyBase::IsBlockedByStage(
	VECTOR start,
	VECTOR end)
{
	StageObjectManager* manager =
		StageObjectManager::GetInstance();

	if (manager == nullptr)
	{
		return false;
	}

	const auto objects = manager->GetStageObjects();

	for (auto obj : objects)
	{
		if (obj == nullptr)
		{
			continue;
		}

		// FloorのAABB・OBB
		Floor* floor = dynamic_cast<Floor*>(obj);

		if (floor)
		{
			for (const CollisionAABB* aabb : floor->GetAABBs())
			{
				if (aabb &&
					CheckLineAABB(
						start,
						end,
						aabb->GetPos(),
						aabb->GetSize()))
				{
					return true;
				}
			}

			for (const CollisionOBB* obb : floor->GetOBBs())
			{
				if (obb &&
					CheckLineOBB(
						start,
						end,
						obb->GetPos(),
						obb->GetSize(),
						obb->GetRotationY()))
				{
					return true;
				}
			}
		}
		// BlockのAABB
		else if (Block* block = dynamic_cast<Block*>(obj))
		{
			for (const CollisionAABB* aabb : block->GetAABBs())
			{
				if (aabb &&
					CheckLineAABB(
						start,
						end,
						aabb->GetPos(),
						aabb->GetSize()))
				{
					return true;
				}
			}
		}
		// その他のStageObjectのAABB
		else
		{
			const CollisionAABB* aabb = obj->GetAABB();

			if (aabb &&
				CheckLineAABB(
					start,
					end,
					aabb->GetPos(),
					aabb->GetSize()))
			{
				return true;
			}
		}
	}

	return false;
}

// ステージとの衝突を考慮して移動する関数
bool EnemyBase::CheckStageCollision(VECTOR pos)
{
	StageObjectManager* manager =
		StageObjectManager::GetInstance();

	if (manager == nullptr)
	{
		return false;
	}

	// 敵の当たり判定を作成
	// 敵の座標を基準にする
	CollisionAABB enemyAABB;

	enemyAABB.SetTargetPos(&pos);
	enemyAABB.SetLocalPos(
		VGet(0.0f, m_CollisionHeight * 0.5f, 0.0f)
	);
	enemyAABB.SetSize(
		VGet(
			m_CollisionRadius * 2.0f,
			m_CollisionHeight,
			m_CollisionRadius * 2.0f
		)
	);

	const auto objects = manager->GetStageObjects();

	for (auto obj : objects)
	{
		if (obj == nullptr)
		{
			continue;
		}

		// Floorとの衝突判定
		Floor* floor = dynamic_cast<Floor*>(obj);

		if (floor)
		{
			// AABB判定
			for (const CollisionAABB* aabb : floor->GetAABBs())
			{
				if (aabb && enemyAABB.CheckAABB(aabb))
				{
					return true;
				}
			}

			// OBB判定
			for (const CollisionOBB* obb : floor->GetOBBs())
			{
				if (obb && obb->CheckAABB(&enemyAABB))
				{
					return true;
				}
			}

			// Cylinder.001の実モデルとの衝突判定
			VECTOR capsulePos1;
			VECTOR capsulePos2;

			// カプセルの中心線の半分の長さ
			float capsuleHalfLength =
				m_CollisionHeight * 0.5f - m_CollisionRadius;

			if (capsuleHalfLength < 0.0f)
			{
				capsuleHalfLength = 0.0f;
			}

			// カプセルの上下端
			capsulePos1 = VGet(
				pos.x,
				pos.y + m_CollisionHeight * 0.5f - capsuleHalfLength,
				pos.z
			);

			capsulePos2 = VGet(
				pos.x,
				pos.y + m_CollisionHeight * 0.5f + capsuleHalfLength,
				pos.z
			);

			if (floor->CheckCylinder001Collision(
				capsulePos1,
				capsulePos2,
				m_CollisionRadius))
			{
				return true;
			}
		}
		// Blockとの衝突判定
		else if (Block* block = dynamic_cast<Block*>(obj))
		{
			for (const CollisionAABB* aabb : block->GetAABBs())
			{
				if (aabb && enemyAABB.CheckAABB(aabb))
				{
					return true;
				}
			}
		}
		// その他のStageObjectとの衝突判定
		else
		{
			const CollisionAABB* aabb = obj->GetAABB();

			if (aabb && enemyAABB.CheckAABB(aabb))
			{
				return true;
			}
		}
	}

	return false;
}

// ステージとの衝突を考慮して移動する関数
void EnemyBase::MoveWithCollision()
{
	// 移動前の座標を保存
	VECTOR prevPos = m_Pos;

	// X軸だけ移動
	m_Pos.x = prevPos.x + m_Move.x;

	if (CheckStageCollision(m_Pos))
	{
		m_Pos.x = prevPos.x;
	}

	// Y軸方向
	m_IsGround = false;

	m_Pos.y = prevPos.y + m_Move.y;

	if (CheckStageCollision(m_Pos))
	{
		// 衝突した場合は移動前の高さに戻す
		m_Pos.y = prevPos.y;

		// 下向きの移動中に衝突した場合は接地
		if (m_Move.y < 0.0f)
		{
			m_IsGround = true;
		}


		// 上下方向の速度を停止
		m_Move.y = 0.0f;
	}
	else
	{
		m_IsGround = false;
	}


	// Z軸だけ移動
	m_Pos.z = prevPos.z + m_Move.z;

	if (CheckStageCollision(m_Pos))
	{
		m_Pos.z = prevPos.z;
	}
}

void EnemyBase::CollectNavigationObstacles()
{
	m_NavigationObstacles.clear();

	auto AddAABB = [this](CollisionAABB* aabb)
		{
			if (aabb == nullptr)
			{
				return;
			}

			VECTOR center = aabb->GetPos();
			VECTOR size = aabb->GetSize();

			// 敵の身体と高さが重ならない障害物は除外
			float obstacleBottom = center.y - size.y / 2.0f;
			float obstacleTop = center.y + size.y / 2.0f;

			float enemyBottom = m_Pos.y;
			float enemyTop = m_Pos.y + m_CollisionHeight;

			if (obstacleTop <= enemyBottom + 0.05f ||
				obstacleBottom >= enemyTop - 0.05f)
			{
				return;
			}

			NavigationObstacle obstacle;
			obstacle.center = center;
			obstacle.size = size;
			obstacle.rotationY = 0.0f;
			obstacle.isOBB = false;

			m_NavigationObstacles.push_back(obstacle);
		};

	auto AddOBB = [this](CollisionOBB* obb)
		{
			if (obb == nullptr)
			{
				return;
			}

			VECTOR center = obb->GetPos();
			VECTOR size = obb->GetSize();

			float obstacleBottom = center.y - size.y / 2.0f;
			float obstacleTop = center.y + size.y / 2.0f;

			float enemyBottom = m_Pos.y;
			float enemyTop = m_Pos.y + m_CollisionHeight;

			if (obstacleTop <= enemyBottom + 0.05f ||
				obstacleBottom >= enemyTop - 0.05f)
			{
				return;
			}

			NavigationObstacle obstacle;
			obstacle.center = center;
			obstacle.size = size;
			obstacle.rotationY = obb->GetRotationY();
			obstacle.isOBB = true;

			m_NavigationObstacles.push_back(obstacle);
		};

	std::vector<StageObject*> stageObjects =
		StageObjectManager::GetInstance()->GetStageObjects();

	for (StageObject* object : stageObjects)
	{
		if (object == nullptr)
		{
			continue;
		}

		// Floor
		Floor* floor = dynamic_cast<Floor*>(object);

		if (floor != nullptr)
		{
			for (CollisionAABB* aabb : floor->GetAABBs())
			{
				AddAABB(aabb);
			}

			for (CollisionOBB* obb : floor->GetOBBs())
			{
				AddOBB(obb);
			}

			continue;
		}

		// Blockとの衝突判定
		else if (Block* block = dynamic_cast<Block*>(object))
		{
			for (CollisionAABB* aabb : block->GetAABBs())
			{
				AddAABB(aabb);
			}
		}
		// その他のStageObject
		else
		{
			AddAABB(object->GetAABB());
		}
	}
}

bool EnemyBase::IsNavigationPathClear(
	VECTOR start,
	VECTOR end,
	float extraClearance) const
{
	for (const NavigationObstacle& obstacle : m_NavigationObstacles)
	{
		// 高さの影響を除き、XZ平面上の経路として判定する
		VECTOR checkStart = start;
		VECTOR checkEnd = end;

		checkStart.y = obstacle.center.y;
		checkEnd.y = obstacle.center.y;

		// 敵の衝突半径 + 追加クリアランス
		float baseMargin = m_CollisionRadius + extraClearance;
		float margin = baseMargin;

		if (obstacle.isOBB)
		{
			float absCos = fabsf(cosf(obstacle.rotationY));
			float absSin = fabsf(sinf(obstacle.rotationY));

			margin = baseMargin * (absCos + absSin);
		}

		VECTOR expandedSize = obstacle.size;

		expandedSize.x += margin * 2.0f;
		expandedSize.z += margin * 2.0f;

		bool hit = false;

		if (obstacle.isOBB)
		{
			hit = CheckLineOBB(checkStart,checkEnd,obstacle.center,expandedSize,obstacle.rotationY);
		}
		else
		{
			hit = CheckLineAABB(checkStart,checkEnd,obstacle.center,expandedSize);
		}

		if (hit)
		{
			return false;
		}
	}

	return true;
}

bool EnemyBase::IsNavigationPointValid(VECTOR point, bool useMargin) const
{
	for (const NavigationObstacle& obstacle : m_NavigationObstacles)
	{
		float localX = point.x - obstacle.center.x;
		float localZ = point.z - obstacle.center.z;

		// 敵の衝突半径のみを考慮する
		float margin = useMargin ? m_CollisionRadius : 0.0f;

		// OBBの場合はローカル座標に変換
		if (obstacle.isOBB)
		{
			float cosRot = cosf(obstacle.rotationY);
			float sinRot = sinf(obstacle.rotationY);

			float rotatedX = localX * cosRot - localZ * sinRot;
			float rotatedZ = localX * sinRot + localZ * cosRot;

			localX = rotatedX;
			localZ = rotatedZ;

			if (useMargin)
			{
				float absCos = fabsf(cosRot);
				float absSin = fabsf(sinRot);

				margin = m_CollisionRadius * (absCos + absSin);
			}
		}

		float halfX = obstacle.size.x / 2.0f + margin;
		float halfZ = obstacle.size.z / 2.0f + margin;

		if (fabsf(localX) < halfX &&
			fabsf(localZ) < halfZ)
		{
			return false;
		}
	}

	return true;
}

// 指定した開始地点から目的地までの経路を構築
bool EnemyBase::BuildNavigationPath(
	VECTOR start,
	VECTOR target,
	std::vector<VECTOR>& path)
{
	path.clear();

	// 障害物情報を最新状態にする
	CollectNavigationObstacles();
	
	if (!IsNavigationPointValid(start, true) || !IsNavigationPointValid(target, true))
	{
		return false;
	}

	struct NavigationNode
	{
		VECTOR pos;
	};

	std::vector<NavigationNode> nodes;

	// 最初のノードは敵の現在地
	nodes.push_back({ start });

	// 最後のノードは逃亡先
	nodes.push_back({ target });

	// 角の周囲に設ける追加の余裕
	const float cornerClearance = 0.5f;

	// 90度の角を何分割するか
	// 4分割なので、各角に5つの地点が生成される
	const int arcSegments = 4;

	for (const NavigationObstacle& obstacle : m_NavigationObstacles)
	{
		// 障害物の外側に経由候補を生成
		float margin = m_CollisionRadius;

		if (obstacle.isOBB)
		{
			float absCos = fabsf(cosf(obstacle.rotationY));
			float absSin = fabsf(sinf(obstacle.rotationY));

			margin = m_CollisionRadius * (absCos + absSin);
		}

		float halfX = obstacle.size.x / 2.0f + margin;
		float halfZ = obstacle.size.z / 2.0f + margin;

		// 4つの角をそれぞれ処理する
		for (int signX = -1; signX <= 1; signX += 2)
		{
			for (int signZ = -1; signZ <= 1; signZ += 2)
			{
				// 角の周囲に複数の経由地点を配置
				for (int i = 0; i <= arcSegments; i++)
				{
					float angle =
						(DX_PI_F * 0.5f) *
						(static_cast<float>(i) / arcSegments);

					float offsetX = cornerClearance * cosf(angle);
					float offsetZ = cornerClearance * sinf(angle);

					// 障害物の角から外側へ配置
					float localX =
						signX * (halfX + offsetX);

					float localZ =
						signZ * (halfZ + offsetZ);

					// OBBならワールド座標に変換
					if (obstacle.isOBB)
					{
						float cosRot = cosf(obstacle.rotationY);
						float sinRot = sinf(obstacle.rotationY);

						float worldX =
							localX * cosRot + localZ * sinRot;

						float worldZ =
							-localX * sinRot + localZ * cosRot;

						localX = worldX;
						localZ = worldZ;
					}

					VECTOR point = VGet(
						obstacle.center.x + localX,
						m_Pos.y,
						obstacle.center.z + localZ
					);

					// 他の障害物に侵入していない地点だけ採用
					if (IsNavigationPointValid(point, true))
					{
						nodes.push_back({ point });
					}
				}
			}
		}
	}

	const int nodeCount = static_cast<int>(nodes.size());

	if (nodeCount < 2)
	{
		return false;
	}

	// ダイクストラ法用の情報
	std::vector<float> distances(nodeCount, FLT_MAX);
	std::vector<int> previous(nodeCount, -1);
	std::vector<bool> visited(nodeCount, false);

	distances[0] = 0.0f;

	for (int count = 0; count < nodeCount; count++)
	{
		int current = -1;
		float minDistance = FLT_MAX;

		// 未確定ノードのうち最も近いものを探す
		for (int i = 0; i < nodeCount; i++)
		{
			if (!visited[i] && distances[i] < minDistance)
			{
				minDistance = distances[i];
				current = i;
			}
		}

		if (current == -1)
		{
			break;
		}

		// 逃亡先に到達
		if (current == 1)
		{
			break;
		}

		visited[current] = true;

		// 現在地点から他のノードへの接続を調べる
		for (int next = 0; next < nodeCount; next++)
		{
			if (visited[next] || current == next)
			{
				continue;
			}

			VECTOR start = nodes[current].pos;
			VECTOR end = nodes[next].pos;

			// 中間経由地点同士の接続には追加の余裕を持たせる
			float extraClearance = 0.0f;

			// ノード番号0は開始地点、1は目的地
			// 2以降が障害物周辺に生成された中間経由地点
			if (current >= 2 && next >= 2)
			{
				extraClearance = cornerClearance;
			}

			// 障害物に遮られている経路は使わない
			if (!IsNavigationPathClear(start, end, extraClearance))
			{
				continue;
			}

			float dx = end.x - start.x;
			float dz = end.z - start.z;

			float distance = sqrtf(dx * dx + dz * dz);
			float newDistance = distances[current] + distance;

			if (newDistance < distances[next])
			{
				distances[next] = newDistance;
				previous[next] = current;
			}
		}
	}

	// 逃亡先まで到達できなかった
	if (previous[1] == -1)
	{
		return false;
	}

	// 最短経路を逆順で取り出す
	std::vector<VECTOR> reversePath;

	int current = 1;

	while (current != 0)
	{
		reversePath.push_back(nodes[current].pos);
		current = previous[current];

		if (current < 0)
		{
			path.clear();
			return false;
		}
	}

	// 敵の現在地を除き、進行順に保存
	for (int i = static_cast<int>(reversePath.size()) - 1; i >= 0; i--)
	{
		path.push_back(reversePath[i]);
	}

	return true;
}

bool EnemyBase::BuildChaseNavigationPath(
	VECTOR start,
	VECTOR playerPos,
	std::vector<VECTOR>& path,
	VECTOR& destination)
{
	path.clear();

	const float approachDistance =
		(m_ChaseApproachDistance > 0.0f)
		? m_ChaseApproachDistance
		: 1.0f;

	const int candidateCount = 8;
	const float pi = 3.14159265f;

	float bestPathLength = FLT_MAX;
	bool foundPath = false;

	std::vector<VECTOR> bestPath;

	// Playerの周囲8方向に接近候補地点を生成
	for (int i = 0; i < candidateCount; i++)
	{
		float angle = (2.0f * pi * i) / candidateCount;

		VECTOR candidate = VGet(
			playerPos.x + cosf(angle) * approachDistance,
			start.y,
			playerPos.z + sinf(angle) * approachDistance
		);

		std::vector<VECTOR> candidatePath;

		// 候補地点までの経路を構築
		if (!BuildNavigationPath(start, candidate, candidatePath))
		{
			continue;
		}

		// 経路全体の長さを計算
		float pathLength = 0.0f;
		VECTOR previous = start;

		for (const VECTOR& point : candidatePath)
		{
			float dx = point.x - previous.x;
			float dz = point.z - previous.z;

			pathLength += sqrtf(dx * dx + dz * dz);
			previous = point;
		}

		// 最短経路の候補を保存
		if (pathLength < bestPathLength)
		{
			bestPathLength = pathLength;
			bestPath = candidatePath;
			destination = candidate;
			foundPath = true;
		}
	}

	if (!foundPath)
	{
		return false;
	}

	path = bestPath;

	return true;
}

// 敵が指定された位置と半径の範囲に当たっているかを判定する関数
bool EnemyBase::IsHit(VECTOR pos, float radius)
{
	// 敵の中心座標と指定された座標の差分を計算
	VECTOR diff = VSub(GetCenterPos(), pos);
	// 差分の二乗距離を計算
	float distSq =
		diff.x * diff.x +
		diff.y * diff.y +
		diff.z * diff.z;
	// 当たり判定の半径を計算
	float hitRadius =
		m_CollisionRadius + radius;
	// 二乗距離が当たり判定の半径の二乗以下であれば当たっていると判定
	return distSq <= hitRadius * hitRadius;
}

// 攻撃のクールタイムを更新する関数
void EnemyBase::UpdateCoolTime()
{
	if (m_ActionCoolTime > 0)
	{
		m_ActionCoolTime--;
	}
}

// プレイヤーに攻撃する共通関数
bool EnemyBase::AttackPlayer(
	float range,
	float dotLimit,
	int damage,
	float faceRot)
{
	Player* player =
		PlayerManager::GetInstance()->GetPlayer();

	if (!player)
	{
		return false;
	}

	VECTOR diff =
		VSub(player->GetPos(), m_Pos);

	float distSq =
		diff.x * diff.x +
		diff.z * diff.z;

	if (distSq > range * range)
	{
		return false;
	}

	VECTOR forward;

	forward.x = sinf(faceRot);
	forward.y = 0.0f;
	forward.z = cosf(faceRot);

	VECTOR toPlayer =
		VNorm(diff);

	float dot =
		VDot(forward, toPlayer);

	if (dot < dotLimit)
	{
		return false;
	}

	player->TakeDamage(damage);

	return true;
}

// プレイヤーに攻撃する共通関数（円形範囲）
bool EnemyBase::AttackPlayerCircle(
	float range,
	int damage)
{
	Player* player =
		PlayerManager::GetInstance()->GetPlayer();

	if (!player)
	{
		return false;
	}

	VECTOR diff =
		VSub(player->GetPos(), m_Pos);

	float distSq =
		diff.x * diff.x +
		diff.z * diff.z;

	if (distSq > range * range)
	{
		return false;
	}

	player->TakeDamage(damage);

	return true;
}

// Animationをクローン先へ複製する共通処理
void EnemyBase::CloneAnimationTo(EnemyBase* clone)
{
	if (!clone)
	{
		return;
	}

	// まず共有されているAnimationを切る
	clone->m_Animation = nullptr;

	// 元にAnimationが存在しない場合は何もしない
	if (!m_Animation)
	{
		return;
	}

	// クローン専用のAnimationを作成
	clone->m_Animation = new Animation();

	// クローン側のモデルにAnimationを設定
	clone->m_Animation->Init(
		clone->m_Handle
	);

	// 現在のAnimation状態を取得
	int currentAnim =
		m_Animation->GetCurrentAnim();

	// 再生中のAnimationが存在する場合のみ再生
	if (currentAnim >= 0)
	{
		clone->m_Animation->Play(
			currentAnim,
			m_Animation->IsLoop(),
			m_Animation->GetPlaySpeed()
		);
	}
}

// プレイヤーの死亡時に敵のステートをリセットする処理を行う関数
void EnemyBase::ResetForPlayerDeath()
{
	// 移動を停止
	m_Move = VGet(0.0f, 0.0f, 0.0f);

	// 共通の攻撃クールタイムをリセット
	m_ActionCoolTime = 0;

	// プレイヤーの発見状態をリセット
	m_IsPlayerDetected = false;
}

void EnemyBase::InitializeCommonAI(
	float viewDistance,
	float viewDotLimit,
	float escapeHPRate,
	float escapeMinDistance,
	float escapeMoveSpeed,
	float escapeArrivalDistance,
	int escapeHealInterval,
	int escapeHealAmount)
{
	m_CommonState = ENEMY_IDLE;

	m_ViewDistance = viewDistance;
	m_ViewDotLimit = viewDotLimit;

	m_EscapeHPRate = escapeHPRate;
	m_EscapeMinDistance = escapeMinDistance;
	m_EscapeMoveSpeed = escapeMoveSpeed;
	m_EscapeArrivalDistance = escapeArrivalDistance;
	m_EscapeHealInterval = escapeHealInterval;
	m_EscapeHealAmount = escapeHealAmount;

	m_EscapeTriggered = false;
	m_EscapeFinished = false;
	m_EscapeTarget = VGet(0.0f, 0.0f, 0.0f);
	m_EscapeTargetSet = false;
	m_EscapeHealFrame = 0;

	m_IsPlayerDetected = false;
}

void EnemyBase::SetCommonEscapePoints(
	const std::vector<VECTOR>& points)
{
	m_EscapePoints = points;
}

void EnemyBase::UpdateCommonChase(VECTOR target, float moveSpeed)
{
	// 経路更新用のフレームカウント
	if (m_ChasePathUpdateFrame < 30)
	{
		m_ChasePathUpdateFrame++;
	}

	// プレイヤーが前回の目的地から2m以上移動したか
	float targetDiffX = target.x - m_LastChaseTarget.x;
	float targetDiffZ = target.z - m_LastChaseTarget.z;

	float targetMoveDistSq =
		targetDiffX * targetDiffX +
		targetDiffZ * targetDiffZ;

	bool targetMoved = targetMoveDistSq >= 4.0f;

	// 経路を再構築するか
	bool needRebuild =
		!m_ChasePathValid ||
		targetMoved ||
		m_ChasePathUpdateFrame >= 30;

	if (needRebuild)
	{
		std::vector<VECTOR> newPath;
		VECTOR newDestination = VGet(0.0f, 0.0f, 0.0f);

		// Player周囲の候補地点から経路を構築
		bool newPathValid = BuildChaseNavigationPath(
			m_Pos,
			target,
			newPath,
			newDestination
		);

		// 新しい経路の構築に成功した場合のみ置き換える
		if (newPathValid)
		{
			m_ChasePath = newPath;
			m_ChasePathIndex = 0;

			m_ChasePathDestination = newDestination;
			m_ChasePathDestinationSet = true;

			m_ChasePathValid = true;
		}
		else if (!m_ChasePathValid)
		{
			// 初回の経路構築に失敗した場合
			m_Move.x = 0.0f;
			m_Move.z = 0.0f;
		}

		// 再構築の管理情報を更新
		m_LastChaseTarget = target;
		m_ChasePathUpdateFrame = 0;
	}

	// 経路を作成できなかった場合は移動しない
	if (!m_ChasePathValid)
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;
		return;
	}

	// 経由地点がなくなった場合
	if (m_ChasePathIndex >= static_cast<int>(m_ChasePath.size()))
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;

		// Playerの方向を向く
		Player* player = PlayerManager::GetInstance()->GetPlayer();

		if (player)
		{
			VECTOR diff = VSub(player->GetPos(), m_Pos);

			if (diff.x * diff.x + diff.z * diff.z > 0.0001f)
			{
				float targetRot =
					atan2f(diff.x, diff.z) + DX_PI_F;

				float rotDiff = targetRot - m_Rot.y;

				while (rotDiff > DX_PI_F)
				{
					rotDiff -= DX_TWO_PI_F;
				}

				while (rotDiff < -DX_PI_F)
				{
					rotDiff += DX_TWO_PI_F;
				}

				const float turnSpeed = 0.05f;

				if (fabsf(rotDiff) > turnSpeed)
				{
					m_Rot.y +=
						(rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
				}
				else
				{
					m_Rot.y = targetRot;
				}
			}
		}
		return;
	}

	// 現在向かう経由地点
	VECTOR waypoint = m_ChasePath[m_ChasePathIndex];

	float diffX = waypoint.x - m_Pos.x;
	float diffZ = waypoint.z - m_Pos.z;

	float distSq = diffX * diffX + diffZ * diffZ;

	// 経由地点に到着したら次へ進む
	if (distSq < 0.25f)
	{
		m_ChasePathIndex++;

		if (m_ChasePathIndex >= static_cast<int>(m_ChasePath.size()))
		{
			m_Move.x = 0.0f;
			m_Move.z = 0.0f;

			// Playerの方向を向く
			Player* player = PlayerManager::GetInstance()->GetPlayer();

			if (player)
			{
				VECTOR diff = VSub(player->GetPos(), m_Pos);

				if (diff.x * diff.x + diff.z * diff.z > 0.0001f)
				{
					float targetRot =
						atan2f(diff.x, diff.z) + DX_PI_F;

					float rotDiff = targetRot - m_Rot.y;

					while (rotDiff > DX_PI_F)
					{
						rotDiff -= DX_TWO_PI_F;
					}

					while (rotDiff < -DX_PI_F)
					{
						rotDiff += DX_TWO_PI_F;
					}

					const float turnSpeed = 0.05f;

					if (fabsf(rotDiff) > turnSpeed)
					{
						m_Rot.y +=
							(rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
					}
					else
					{
						m_Rot.y = targetRot;
					}
				}
			}
			return;
		}

		waypoint = m_ChasePath[m_ChasePathIndex];

		diffX = waypoint.x - m_Pos.x;
		diffZ = waypoint.z - m_Pos.z;

		distSq = diffX * diffX + diffZ * diffZ;
	}

	// 経由地点へ向かって移動
	float length = sqrtf(distSq);

	if (length > 0.001f)
	{
		m_Move.x = (diffX / length) * moveSpeed;
		m_Move.z = (diffZ / length) * moveSpeed;

		// 移動方向を向く
		float targetRot =
			atan2f(diffX, diffZ) + DX_PI_F;

		float rotDiff = targetRot - m_Rot.y;

		while (rotDiff > DX_PI_F)
		{
			rotDiff -= DX_TWO_PI_F;
		}

		while (rotDiff < -DX_PI_F)
		{
			rotDiff += DX_TWO_PI_F;
		}

		const float turnSpeed = 0.05f;

		if (fabsf(rotDiff) > turnSpeed)
		{
			m_Rot.y +=
				(rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
		}
		else
		{
			m_Rot.y = targetRot;
		}
	}
}

void EnemyBase::UpdateCommonEscapeTrigger()
{
	// 逃亡設定が無効なら何もしない
	if (m_EscapeHPRate <= 0.0f)
	{
		return;
	}

	// HPが設定割合以下になったら逃亡フラグを立てる
	if (!m_EscapeTriggered &&
		m_HP <= static_cast<int>(m_MaxHP * m_EscapeHPRate))
	{
		m_EscapeTriggered = true;
	}

	// 逃亡済みなら再度逃亡しない
	if (m_EscapeFinished)
	{
		return;
	}

	// 攻撃中は攻撃終了まで逃亡を保留
	if (IsAttackAction())
	{
		return;
	}

	// すでに逃亡中・逃亡後の待機中なら変更しない
	if (m_CommonState == ENEMY_ESCAPE ||
		m_CommonState == ENEMY_ESCAPE_WAIT)
	{
		return;
	}

	// 逃亡開始
	if (m_EscapeTriggered)
	{
		m_CommonState = ENEMY_ESCAPE;
	}
}

void EnemyBase::UpdateCommonPlayerDetection()
{
	// 待機中、または逃亡完了後の待機中だけ視界判定
	if (m_CommonState == ENEMY_IDLE ||
		(m_CommonState == ENEMY_ESCAPE_WAIT &&
			m_EscapeFinished))
	{
		UpdatePlayerDetection(
			m_ViewDistance,
			m_ViewDotLimit
		);
	}

	// プレイヤーを発見済みなら追跡へ移行
	if (m_IsPlayerDetected)
	{
		if (m_CommonState == ENEMY_IDLE ||
			(m_CommonState == ENEMY_ESCAPE_WAIT &&
				m_EscapeFinished))
		{
			m_CommonState = ENEMY_CHASE;
		}
	}
}

void EnemyBase::UpdateCommonFacing()
{
	// 未発見なら向きを変えない
	if (!m_IsPlayerDetected)
	{
		return;
	}

	// 攻撃中は向きを固定
	if (IsAttackAction())
	{
		return;
	}

	// 逃亡中・逃亡後の待機中はプレイヤーを向かない
	if (m_CommonState == ENEMY_ESCAPE ||
		m_CommonState == ENEMY_ESCAPE_WAIT ||
		m_CommonState == ENEMY_CHASE)
	{
		return;
	}

	Player* player =
		PlayerManager::GetInstance()->GetPlayer();

	if (!player)
	{
		return;
	}

	VECTOR diff =
		VSub(player->GetPos(), m_Pos);

	float distSq =
		diff.x * diff.x +
		diff.z * diff.z;

	if (distSq <= 0.000001f)
	{
		return;
	}

	float targetRot =
		atan2f(diff.x, diff.z) + DX_PI_F;

	float rotDiff = targetRot - m_Rot.y;

	while (rotDiff > DX_PI_F)
	{
		rotDiff -= DX_TWO_PI_F;
	}

	while (rotDiff < -DX_PI_F)
	{
		rotDiff += DX_TWO_PI_F;
	}

	const float turnSpeed = 0.05f;

	if (fabsf(rotDiff) > turnSpeed)
	{
		m_Rot.y +=
			(rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
	}
	else
	{
		m_Rot.y = targetRot;
	}
}

void EnemyBase::UpdateCommonEscape()
{
	// 逃亡先がまだ決まっていない場合
	if (!m_EscapeTargetSet)
	{
		// 逃亡ポイントと距離の組み合わせ
		struct EscapePointCandidate
		{
			VECTOR point;
			float distSq;
		};

		std::vector<EscapePointCandidate> candidates;

		// 登録された逃亡ポイントから最も近い場所を選択
		for (const VECTOR& point : m_EscapePoints)
		{
			float dx = point.x - m_Pos.x;
			float dz = point.z - m_Pos.z;

			float distSq = dx * dx + dz * dz;

			// 近すぎるポイントは除外
			if (distSq <
				m_EscapeMinDistance * m_EscapeMinDistance)
			{
				continue;
			}

			EscapePointCandidate candidate;
			candidate.point = point;
			candidate.distSq = distSq;

			candidates.push_back(candidate);
		}

		// 距離が近い順に並べ替え
		std::sort(
			candidates.begin(),
			candidates.end(),
			[](const EscapePointCandidate& a,
				const EscapePointCandidate& b)
			{
				return a.distSq < b.distSq;
			}
		);

		// 近いポイントから順番に経路構築を試す
		bool found = false;

		for (const EscapePointCandidate& candidate : candidates)
		{
			m_EscapeTarget = candidate.point;

			if (BuildNavigationPath(
				m_Pos,
				m_EscapeTarget,
				m_EscapePath))
			{
				found = true;
				m_EscapePathIndex = 0;
				break;
			}
		}

		m_EscapeTargetSet = found;

		if (!found)
		{
			m_Move.x = 0.0f;
			m_Move.z = 0.0f;

			if (m_Animation)
			{
				m_Animation->Play(
					m_AnimSet.Get(AnimID::Idle),
					true
				);
			}

			return;
		}
	}

	// 経路が存在しない場合はその場で待機
	if (m_EscapePath.empty())
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;

		if (m_Animation)
		{
			m_Animation->Play(
				m_AnimSet.Get(AnimID::Idle),
				true
			);
		}

		return;
	}

	// 現在の経由地点に到着しているか確認
	while (m_EscapePathIndex <
		static_cast<int>(m_EscapePath.size()))
	{
		VECTOR waypoint =
			m_EscapePath[m_EscapePathIndex];

		float dx = waypoint.x - m_Pos.x;
		float dz = waypoint.z - m_Pos.z;

		float distSq = dx * dx + dz * dz;
		float dist = sqrtf(distSq);

		bool isLastPoint =
			(m_EscapePathIndex ==
				static_cast<int>(m_EscapePath.size()) - 1);

		// 最終地点と中間地点で到着判定を分ける
		float arrivalDistance = isLastPoint
			? m_EscapeArrivalDistance
			: 0.2f;

		if (dist <= arrivalDistance)
		{
			m_EscapePathIndex++;
		}
		else
		{
			break;
		}
	}

	// 全経由地点を通過したら逃亡完了
	if (m_EscapePathIndex >=
		static_cast<int>(m_EscapePath.size()))
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;

		m_EscapeFinished = true;
		m_CommonState = ENEMY_ESCAPE_WAIT;
		m_EscapeHealFrame = 0;

		// プレイヤー発見状態をリセット
		m_IsPlayerDetected = false;

		if (m_Animation)
		{
			m_Animation->Play(
				m_AnimSet.Get(AnimID::Idle),
				true
			);
		}

		return;
	}

	// 現在向かっている経由地点
	VECTOR waypoint =
		m_EscapePath[m_EscapePathIndex];

	VECTOR diff = VSub(waypoint, m_Pos);

	float distSq =
		diff.x * diff.x +
		diff.z * diff.z;

	float dist = sqrtf(distSq);

	// 経由地点へ移動
	if (dist > 0.001f)
	{
		m_Move.x =
			diff.x / dist * m_EscapeMoveSpeed;

		m_Move.z =
			diff.z / dist * m_EscapeMoveSpeed;

		// 経由地点の方向を向く
		float targetRot =
			atan2f(diff.x, diff.z) + DX_PI_F;

		float rotDiff = targetRot - m_Rot.y;

		while (rotDiff > DX_PI_F)
		{
			rotDiff -= DX_TWO_PI_F;
		}

		while (rotDiff < -DX_PI_F)
		{
			rotDiff += DX_TWO_PI_F;
		}

		const float turnSpeed = 0.05f;

		if (fabsf(rotDiff) > turnSpeed)
		{
			m_Rot.y +=
				(rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
		}
		else
		{
			m_Rot.y = targetRot;
		}
	}
	else
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;
	}

	if (m_Animation)
	{
		m_Animation->Play(
			m_AnimSet.Get(AnimID::Run),
			true
		);
	}
}

void EnemyBase::UpdateCommonEscapeWait()
{
	m_Move.x = 0.0f;
	m_Move.z = 0.0f;

	if (m_Animation)
	{
		m_Animation->Play(
			m_AnimSet.Get(AnimID::Idle),
			true
		);
	}

	m_EscapeHealFrame++;

	if (m_EscapeHealInterval <= 0 ||
		m_EscapeHealFrame < m_EscapeHealInterval)
	{
		return;
	}

	m_EscapeHealFrame = 0;

	if (m_HP < m_MaxHP)
	{
		m_HP += m_EscapeHealAmount;

		if (m_HP > m_MaxHP)
		{
			m_HP = m_MaxHP;
		}
	}
}