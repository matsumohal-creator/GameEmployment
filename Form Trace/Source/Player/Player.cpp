#include "Player.h"
#include "../Input//Input.h"
#include "../MyMath/MyMath.h"
#include "../Collision/CollisionManager.h"
#include "../Collision/CollisionAABB.h"
#include "../Collision/CollisionSphere.h"
#include "../Collision/CollisionOBB.h"
#include "../StageObject/StageObject.h"
#include "../StageObject/Floor/Floor.h"
#include "../StageObject/Block/Block.h"
#include "../Enemy/EnemyManager.h"
#include "../Bullet/BulletManager.h"
#include "../Bullet/MarkBullet/MarkBullet.h"
#include <cmath>
#include "../Camera/CameraManager.h"

constexpr float ROTATION_SPEED = 0.1f;
constexpr float MOVE_SPEED = 0.1f;
constexpr float JUMP_POW = 0.25f;
constexpr float GRAVITY = 0.01f;
constexpr int DODGE_HOLD_FRAME = 10; // ステップの入力を受け付けるまでのフレーム数
// スタミナ消費設定
constexpr int DODGE_STAMINA_COST = 20; // ステップ1回の消費量
constexpr int DASH_STAMINA_INTERVAL = 5; // 5フレームごとに消費

// コンストラクタ
Player::Player()
{
	// コンストラクタではメンバ変数を0初期化するくらい
	// ややこしい処理はしないこと
	m_Handle = -1;
	m_PlayerModelHandle = -1;
	m_Pos = VGet(0.0f, 0.0f, 0.0f);
	m_Rot = VGet(0.0f, 0.0f, 0.0f);
	m_Scale = VGet(1.0f, 1.0f, 1.0f);
	m_Move = VGet(0.0, 0.0f, 0.0f);
	m_PrevPos = VGet(0.0, 0.0f, 0.0f);
	m_AABB = nullptr;
	m_SphereCollision = nullptr;
	m_PlayerModelHandle = 0;
	m_PlayerTransform = nullptr;
	m_MarkedEnemy = nullptr;
	m_LockOnEnemy = nullptr;
	m_IsDash = false;
	m_IsDodge = false;
	m_IsDodgeInvincible = false;
	m_DodgeFrame = 0;
	m_DodgeMove = VGet(0.0f, 0.0f, 0.0f);
	m_IsGuard = false;
	m_CurrentAnimSet = nullptr;
	m_GuardState = GuardState::None;
	m_IsDead = false;
	m_HP = 0;
	m_MaxHP = 0;
	m_HealGauge = 0;
	m_HealGaugeFrame = 0;
}

// デストラクタ
Player::~Player()
{
	// 終了処理を呼べば削除した時の後始末忘れを防げる
	Fin();
}

// 初期化
void Player::Init()
{
}

// ロード
void Player::Load()
{
	// プレイヤー専用の騎士モデルを読み込む
	m_PlayerModelHandle  = MV1LoadModel("Data/Player/Knight.x");
	// Player自身のモデルとして使用する
	m_Handle = m_PlayerModelHandle;
}

// 開始
void Player::Start()
{
	// 移動量を初期化
	m_Move = VGet(0.0, 0.0f, 0.0f);

	// AABBの当たり判定を設定
	m_AABB = CollisionManager::GetInstance()->CreateAABB();
	m_AABB->SetTargetPos(&m_Pos);
	m_AABB->SetLocalPos(VGet(0.0f, 0.8f, 0.0f));
	m_AABB->SetSize(VGet(1.0f, 1.5f, 1.0f));

	// 球の当たり判定を設定
	m_SphereCollision = CollisionManager::GetInstance()->CreateSphere();
	m_SphereCollision->SetTargetPos(&m_Pos);
	m_SphereCollision->SetLocalPos(VGet(0.0f, 1.0f, 0.0f));
	m_SphereCollision->SetRadius(0.5f);

	// HPを初期化
	m_MaxHP = 100;
	m_HP = m_MaxHP;
	m_MaxJumpCount = 2;
	m_JumpCount = 0;
	m_IsDead = false;
	m_HealGauge = 100;
	m_HealGaugeFrame = 0;
	m_MaxStamina = 100;
	m_Stamina = 100;
	m_DefaultAttack = 10;
	m_Attack = m_DefaultAttack;
	m_IsDodge = false;
	m_DodgeFrame = 0;
	m_DodgeMove = VGet(0.0f, 0.0f, 0.0f);
	m_GuardState = GuardState::None;
	m_PlayerTransform = new PlayerTransform(this);
	// 騎士モデルのアニメ定義
	m_DefaultAnimSet.Set(AnimID::Idle, 12);
	m_DefaultAnimSet.Set(AnimID::Walk, 80);
	m_DefaultAnimSet.Set(AnimID::Run, 62);
	m_DefaultAnimSet.Set(AnimID::Dead, 4);
	m_DefaultAnimSet.Set(AnimID::GuardStart, 31);
	m_DefaultAnimSet.Set(AnimID::GuardLoop, 34);
	m_DefaultAnimSet.Set(AnimID::Step, 7);
	m_DefaultAnimSet.Set(AnimID::LightAttack, 22);
	m_DefaultAnimSet.Set(AnimID::HeavyAttack, 24);


	// 現在のアニメセットを騎士に設定
	m_CurrentAnimSet = &m_DefaultAnimSet;
	m_Animation = new Animation();
	m_Animation->Init(m_Handle);

	// まず待機アニメ
	m_Animation->Play(
		m_CurrentAnimSet->Get(AnimID::Idle),
		true
	);
}

// ステップ
void Player::Step()
{
	if (m_IsDead)
	{
		return;
	}

	// 変身していない間は時間経過でゲージを増加
	if (!m_PlayerTransform->IsTransform())
	{
		m_HealGaugeFrame++;

		if (m_HealGaugeFrame >=
			HEAL_GAUGE_PASSIVE_INTERVAL)
		{
			AddHealGauge(1);
			m_HealGaugeFrame = 0;
		}
	}
	else
	{
		m_HealGaugeFrame = 0;
	}

	// 死亡した敵への参照を解除
	if (m_LockOnEnemy &&
		m_LockOnEnemy->IsDead())
	{
		m_LockOnEnemy = nullptr;
	}

	if (m_MarkedEnemy &&
		m_MarkedEnemy->IsDead())
	{
		m_MarkedEnemy = nullptr;
	}

	// 移動量は毎フレームリセット
	m_Move = VGet(0.0, m_Move.y, 0.0f);

	// 移動速度を設定
	float speed = MOVE_SPEED;

	// 重力
	m_Move.y -= GRAVITY;

	float inputX = Input::GetMoveX();
	float inputY = Input::GetMoveY();

	float inputLength =
		std::sqrt(inputX * inputX + inputY * inputY);

	// 斜め入力でも移動速度が速くなりすぎないようにする
	if (inputLength > 1.0f)
	{
		inputX /= inputLength;
		inputY /= inputLength;
		inputLength = 1.0f;
	}

	// 攻撃中に移動できるか
	bool attackCanMove =
		!m_PlayerTransform->IsAttack() ||
		m_PlayerTransform->GetAttackData().canMove;

	// カメラの水平回転角を取得
	float cameraYaw = 0.0f;

	CameraManager* cameraManager = CameraManager::GetInstance();

	if (cameraManager)
	{
		CameraBase* camera = cameraManager->GetCamera(CAMERA);

		if (camera)
		{
			cameraYaw = camera->GetRot().y;
		}
	}

	// カメラ基準の移動方向を計算
	float sinYaw = std::sin(cameraYaw);
	float cosYaw = std::cos(cameraYaw);

	// inputY は上方向がマイナスなので符号を反転する
	float moveX = inputX * cosYaw - inputY * sinYaw;
	float moveZ = -inputX * sinYaw - inputY * cosYaw;

	m_IsDash =
		attackCanMove &&
		Input::IsInputKey(ACTION_DODGE) &&
		m_ShiftFrame >= 10;

	if (m_IsGuard)
	{
		speed *= 0.4f;
	}


	if (m_IsDash &&
		m_Stamina > 0 &&
		inputLength > 0.1f)
	{
		// ダッシュ中は移動速度を上げる
		speed *= 2.0f;

		// 2フレームごとにスタミナを1消費
		if (m_ShiftFrame % DASH_STAMINA_INTERVAL == 0)
		{
			m_Stamina--;

			if (m_Stamina < 0)
			{
				m_Stamina = 0;
			}
		}
	}


	if (m_IsDodge)
	{
		// ステップ中はステップ専用の移動量を使う
		m_Move.x = m_DodgeMove.x;
		m_Move.z = m_DodgeMove.z;

		m_DodgeFrame--;

		if (m_DodgeFrame <= 0)
		{
			m_IsDodge = false;
			m_IsDodgeInvincible = false;
		}
	}
	else
	{
		if (attackCanMove)
		{
			// カメラ基準の全方向移動
			m_Move.x = moveX * speed;
			m_Move.z = moveZ * speed;

			// 入力があるときだけ、移動方向を向く
			if (inputLength > 0.1f)
			{
				m_Rot.y = std::atan2(moveX, moveZ);

				// 回転値を0～2πに収める
				if (m_Rot.y < 0.0f)
				{
					m_Rot.y += DX_TWO_PI_F;
				}
			}
		}
		else
		{
			// 攻撃中の移動・方向転換を禁止
			m_Move.x = 0.0f;
			m_Move.z = 0.0f;
		}
	}

	// Shiftキーでステップ
	// Shiftキーを押してから10フレーム以内に離したらステップする
	// 10フレーム以上押し続けた場合はダッシュ
	bool shiftInput =
		Input::IsInputKey(ACTION_DODGE);

	if (shiftInput)
	{
		m_ShiftFrame++;
	}
	else
	{
		// Shiftを離した瞬間
		if (m_ShiftFrame > 0 &&
			m_ShiftFrame < 10)
		{
			// ガード中はステップできない
			if (!m_IsGuard)
			{
				// 攻撃中かどうか
				bool isAttacking =
					m_PlayerTransform->IsAttack();

				// 攻撃中なら、回避可能フレームに達しているか確認
				bool canDodge =
					!isAttacking ||
					m_PlayerTransform->CanDodge();

				// スタミナが足りている場合のみステップ開始
				if (canDodge &&
					m_Stamina >= DODGE_STAMINA_COST)
				{
					// 攻撃中なら攻撃をキャンセル
					if (isAttacking)
					{
						m_PlayerTransform->CancelAttack();
					}

					// ステップ開始
					StartDodge();
				}
			}
		}

		m_ShiftFrame = 0;
	}

	// ダッシュ中・ステップ中はスタミナを回復しない
	if (!m_IsDash && !m_IsDodge)
	{
		if (m_Stamina < m_MaxStamina)
		{
			m_Stamina++;
		}

		if (m_Stamina > m_MaxStamina)
		{
			m_Stamina = m_MaxStamina;
		}
	}

	// Zキーでジャンプ
	if (Input::IsTriggerKey(ACTION_JUMP) &&
		m_JumpCount < m_MaxJumpCount)
	{
		m_Move.y = JUMP_POW;
		m_JumpCount++;
		m_IsGround = false;
	}

	if (Input::IsTriggerKey(ACTION_LOCKON))
	{
		// 既にロックしているなら解除
		if (m_LockOnEnemy)
		{
			m_LockOnEnemy = nullptr;
		}
		else
		{
			const float LOCK_ON_MAX_DISTANCE = 30.0f;
			const float lockOnMaxDistSq =
				LOCK_ON_MAX_DISTANCE * LOCK_ON_MAX_DISTANCE;

			EnemyBase* nearest = nullptr;
			float nearestDistSq = FLT_MAX;

			for (auto enemy : EnemyManager::GetInstance()->GetEnemyList())
			{
				if (!enemy || enemy->IsDead())
					continue;

				VECTOR diff = VSub(enemy->GetPos(), m_Pos);

				float distSq =
					diff.x * diff.x +
					diff.y * diff.y +
					diff.z * diff.z;

				// 最大距離より遠い敵は候補にしない
				if (distSq > lockOnMaxDistSq)
					continue;

				if (distSq < nearestDistSq)
				{
					nearestDistSq = distSq;
					nearest = enemy;
				}
			}

			m_LockOnEnemy = nearest;
		}
	}

	if (Input::IsTriggerKey(ACTION_MARK))
	{
		BulletBase* bullet =
			BulletManager::GetInstance()->CreateBullet(MARK_BULLET);

		VECTOR front = MyMath::VecForwardZX(m_Rot.y);

		bullet->SetTransform(
			VGet(
				m_Pos.x,
				m_Pos.y + 1.0f,
				m_Pos.z
			),
			VGet(0.0f, 0.0f, 0.0f),
			VGet(1.0f, 1.0f, 1.0f)
		);

		bullet->SetMove(
			VScale(front, 0.3f)
		);
	}

	if (Input::IsTriggerKey(ACTION_TRANSFORM))
	{
		if (!m_PlayerTransform->IsTransform())
		{
			if (m_MarkedEnemy)
			{
				m_PlayerTransform->Transform(m_MarkedEnemy);
			}
		}
		else
		{
			m_PlayerTransform->ReleaseTransform();
		}
	}

	m_IsGuard = Input::IsInputKey(ACTION_GUARD);

	bool guardInput =
		Input::IsInputKey(ACTION_GUARD) &&
		!m_PlayerTransform->IsTransform();

	// ガード状態遷移
	switch (m_GuardState)
	{
	case GuardState::None:

		if (guardInput)
		{
			m_GuardState = GuardState::Start;

			m_Animation->Play(
				m_CurrentAnimSet->Get(AnimID::GuardStart),
				false
			);
		}
		break;

	case GuardState::Start:

		if (!guardInput)
		{
			m_GuardState = GuardState::None;
		}
		else if (m_Animation->IsEnd())
		{
			m_GuardState = GuardState::Loop;

			m_Animation->Play(
				m_CurrentAnimSet->Get(AnimID::GuardLoop),
				true
			);
		}
		break;

	case GuardState::Loop:

		if (!guardInput)
		{
			m_GuardState = GuardState::None;
		}
		break;
	}

	// 実際のガード判定
	m_IsGuard = (m_GuardState != GuardState::None);

	m_PlayerTransform->UpdateAttack();

	// アニメーション切り替え
	if (m_PlayerTransform->IsAttack())
	{
	}
	else if (m_GuardState == GuardState::Start ||
		m_GuardState == GuardState::Loop)
	{
	}
	else if (m_IsDodge)
	{
		m_Animation->Play(
			m_CurrentAnimSet->Get(AnimID::Step),
			false
		);
	}
	else if (inputLength > 0.1f)
	{
		if (m_IsDash)
		{
			m_Animation->Play(
				m_CurrentAnimSet->Get(AnimID::Run),
				true
			);
		}
		else
		{
			m_Animation->Play(
				m_CurrentAnimSet->Get(AnimID::Walk),
				true
			);
		}
	}
	else
	{
		m_Animation->Play(
			m_CurrentAnimSet->Get(AnimID::Idle),
			true
		);
	}

	if (Input::IsTriggerKey(ACTION_LIGHT_ATTACK))
	{
		if (!m_IsGuard &&
			!m_PlayerTransform->IsAttack() &&
			!m_IsDash)
		{
			m_PlayerTransform->StartLightAttack();
		}
	}

	if (Input::IsTriggerKey(ACTION_HEAVY_ATTACK))
	{
		if (!m_IsGuard &&
			!m_PlayerTransform->IsAttack() &&
			!m_IsDash)
		{
			m_PlayerTransform->StartHeavyAttack();
		}
	}

	// 移動不可の攻撃中は移動量を強制的に0にする
	if (m_PlayerTransform->IsAttack() &&
		!m_PlayerTransform->GetAttackData().canMove)
	{
		m_Move.x = 0.0f;
		m_Move.z = 0.0f;
	}

	// 移動前の座標を記録
	m_PrevPos = m_Pos;

	// 移動量を反映
	m_Pos = MyMath::VecAdd(m_Pos, m_Move);
}

// 更新
void Player::Update()
{
	// アニメーション更新
	m_Animation->Update();

	// 生存中のみ変身・解除処理
	if (!m_IsDead)
	{
		m_PlayerTransform->UpdateTransform();
	}

	// 3Dモデルの座標を設定する
	MV1SetPosition(m_Handle, m_Pos);
	// 3Dモデルの回転値を設定する
	//MV1SetRotationXYZ(m_Handle, m_Rot);
	
	VECTOR modelRot = m_Rot;
	modelRot.y += DX_PI_F;

	MV1SetRotationXYZ(
		m_Handle,
		modelRot
	);

	// 3Dモデルのスケールを設定する
	MV1SetScale(m_Handle, m_Scale);
}

// 描画
void Player::Draw()
{
	// 3Dモデルを描画する
	MV1DrawModel(m_Handle);

	if (m_LockOnEnemy)
	{
		VECTOR pos = m_LockOnEnemy->GetPos();

		DrawSphere3D(
			pos,
			0.5f,
			16,
			GetColor(255, 255, 0),
			GetColor(255, 255, 0),
			TRUE
		);
	}
}

// 終了
void Player::Fin()
{
	// PlayerTransformを削除
	delete m_PlayerTransform;
	m_PlayerTransform = nullptr;

	// アニメーションを削除
	delete m_Animation;
	m_Animation = nullptr;

	// Player自身が所有する騎士モデルだけを削除
	if (m_PlayerModelHandle != -1)
	{
		MV1DeleteModel(m_PlayerModelHandle);
		m_PlayerModelHandle = -1;
	}

	// 現在のモデルハンドルを無効化
	// 変身中ならEnemyManager所有のモデルを指している可能性があるため、
	// ここではMV1DeleteModelを呼ばない
	m_Handle = -1;
	m_CurrentAnimSet = nullptr;
}

// ダメージを受ける
void Player::TakeDamage(int damage)
{
	// すでに死亡している場合はダメージを受けない
	if (m_IsDead)
	{
		return;
	}

	// ステップ中は無敵
	if (m_IsDodgeInvincible)
	{
		return;
	}

	// ガードしているときはダメージを8割減
	if (m_IsGuard)
	{
		damage *= 0.2f;
	}
	// HPからダメージを引く
	m_HP -= damage;
	// HPが0未満にならないようにする
	if (m_HP <= 0)
	{
		m_HP = 0;
		m_IsDead = true;

		// ステップ・ガード状態を解除
		m_IsDodge = false;
		m_IsDodgeInvincible = false;
		m_IsGuard = false;
		m_GuardState = GuardState::None;

		// 死亡アニメーションを再生
		if (m_Animation && m_CurrentAnimSet)
		{
			m_Animation->Play(m_CurrentAnimSet->Get(AnimID::Dead), false);
		}
	}
}

// HPを回復する
void Player::Heal(int amount)
{
	// 死亡中、または回復量が0以下なら回復しない
	if (m_IsDead || amount <= 0)
	{
		return;
	}

	// 最大HPを超えないように回復
	if (amount > m_MaxHP - m_HP)
	{
		m_HP = m_MaxHP;
	}
	else
	{
		m_HP += amount;
	}
}

// 回復ゲージを増加
void Player::AddHealGauge(int amount)
{
	if (amount <= 0)
	{
		return;
	}

	m_HealGauge += amount;

	if (m_HealGauge > HEAL_GAUGE_MAX)
	{
		m_HealGauge = HEAL_GAUGE_MAX;
	}
}

// 回復ゲージを全消費して取得
int Player::ConsumeHealGauge()
{
	int consumedGauge = m_HealGauge;

	m_HealGauge = 0;
	m_HealGaugeFrame = 0;

	return consumedGauge;
}

// ステージオブジェクトとの当たり判定
void Player::CheckHitStageObjects(const std::vector<StageObject*> objects)
{
	// 移動前の座標に戻す
	m_Pos = m_PrevPos;

	// X軸だけ移動させて当たり判定
	m_Pos.x += m_Move.x;

	for (auto obj : objects)
	{
		Floor* floor = dynamic_cast<Floor*>(obj);
		if (floor)
		{
			bool isHit = false;

			// AABB判定
			for (const CollisionAABB* aabb : floor->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			// OBB判定
			if (!isHit)
			{
				for (const CollisionOBB* obb : floor->GetOBBs())
				{
					if (!obb) continue;

					if (obb->CheckAABB(m_AABB))
					{
						isHit = true;
						break;
					}
				}
			}

			// Cylinder.001 衝突判定
			if (!isHit)
			{
				VECTOR capsulePos1 =
					VGet(
						m_Pos.x,
						m_Pos.y + 0.45f,
						m_Pos.z
					);

				VECTOR capsulePos2 =
					VGet(
						m_Pos.x,
						m_Pos.y + 0.55f,
						m_Pos.z
					);

				if (floor->CheckCylinder001Collision(
					capsulePos1,
					capsulePos2,
					0.45f))
				{
					isHit = true;
				}
			}

			if (isHit)
			{
				m_Pos.x = m_PrevPos.x;
				break;
			}
		}
		else if (Block* block = dynamic_cast<Block*>(obj))
		{
			bool isHit = false;

			for (const CollisionAABB* aabb : block->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			if (isHit)
			{
				m_Pos.x = m_PrevPos.x;
			}
		}
		else
		{
			const CollisionAABB* objAABB = obj->GetAABB();

			if (!objAABB) continue;

			if (m_AABB->CheckAABB(objAABB))
			{
				m_Pos.x = m_PrevPos.x;
			}
		}
	}

	// Y軸判定前
	m_IsGround = false;

	// Y軸だけ移動させて当たり判定
	m_Pos.y += m_Move.y;

	for (auto obj : objects)
	{
		Floor* floor = dynamic_cast<Floor*>(obj);

		if (floor)
		{
			bool isHit = false;

			// AABB判定
			for (const CollisionAABB* aabb : floor->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			// OBB判定
			if (!isHit)
			{
				for (const CollisionOBB* obb : floor->GetOBBs())
				{
					if (!obb) continue;

					if (obb->CheckAABB(m_AABB))
					{
						isHit = true;
						break;
					}
				}
			}

			if (isHit)
			{
				m_Pos.y = m_PrevPos.y;
				m_Move.y = 0.0f;
				m_IsGround = true;
				m_JumpCount = 0;
				break;
			}
		}
		else if (Block* block = dynamic_cast<Block*>(obj))
		{
			bool isHit = false;

			for (const CollisionAABB* aabb : block->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			if (isHit)
			{
				m_Pos.y = m_PrevPos.y;
				m_Move.y = 0.0f;
				m_IsGround = true;
				m_JumpCount = 0;
			}
		}
		else
		{
			const CollisionAABB* objAABB = obj->GetAABB();

			if (!objAABB) continue;

			if (m_AABB->CheckAABB(objAABB))
			{
				m_Pos.y = m_PrevPos.y;
				m_Move.y = 0.0f;
				m_IsGround = true;
			}
		}
	}

	// Z軸だけ移動させて当たり判定
	m_Pos.z += m_Move.z;

	for (auto obj : objects)
	{
		Floor* floor = dynamic_cast<Floor*>(obj);

		if (floor)
		{
			bool isHit = false;

			// AABB判定
			for (const CollisionAABB* aabb : floor->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			// OBB判定
			if (!isHit)
			{
				for (const CollisionOBB* obb : floor->GetOBBs())
				{
					if (!obb) continue;

					if (obb->CheckAABB(m_AABB))
					{
						isHit = true;
						break;
					}
				}
			}

			// Cylinder.001 MV1衝突判定
			if (!isHit)
			{
				VECTOR capsulePos1 =
					VGet(
						m_Pos.x,
						m_Pos.y + 0.45f,
						m_Pos.z
					);

				VECTOR capsulePos2 =
					VGet(
						m_Pos.x,
						m_Pos.y + 0.55f,
						m_Pos.z
					);

				if (floor->CheckCylinder001Collision(
					capsulePos1,
					capsulePos2,
					0.45f))
				{
					isHit = true;
				}
			}

			if (isHit)
			{
				m_Pos.z = m_PrevPos.z;
				break;
			}
		}
		else if (Block* block = dynamic_cast<Block*>(obj))
		{
			bool isHit = false;

			for (const CollisionAABB* aabb : block->GetAABBs())
			{
				if (!aabb) continue;

				if (m_AABB->CheckAABB(aabb))
				{
					isHit = true;
					break;
				}
			}

			if (isHit)
			{
				m_Pos.z = m_PrevPos.z;
			}
		}
		else
		{
			const CollisionAABB* objAABB = obj->GetAABB();

			if (!objAABB) continue;

			if (m_AABB->CheckAABB(objAABB))
			{
				m_Pos.z = m_PrevPos.z;
			}
		}
	}
}

// マークしているエネミーの参照を設定する関数
void Player::SetMarkedEnemy(EnemyBase* enemy)
{
	m_MarkedEnemy = enemy;
}

void Player::StartDodge()
{
	// 必要なスタミナがなければステップできない
	if (m_Stamina < DODGE_STAMINA_COST)
	{
		return;
	}

	// ステップ開始時に固定量を消費
	m_Stamina -= DODGE_STAMINA_COST;

	VECTOR front = MyMath::VecForwardZX(m_Rot.y);

	m_IsDodge = true;
	m_IsDodgeInvincible = true;
	m_DodgeFrame = 10;

	m_DodgeMove = VScale(front, 0.4f);
}

// リスポーン処理
void Player::Respawn(VECTOR pos)
{
	// 復帰地点へ移動
	m_Pos = pos;

	// HP全回復
	m_HP = m_MaxHP;

	// スタミナ全回復
	m_Stamina = m_MaxStamina;

	// 移動量リセット
	m_Move = VGet(0.0f, 0.0f, 0.0f);

	// 前回座標も復帰地点に合わせる
	m_PrevPos = m_Pos;

	// ステップ状態解除
	m_IsDodge = false;
	m_IsDodgeInvincible = false;
	m_DodgeFrame = 0;
	m_DodgeMove = VGet(0.0f, 0.0f, 0.0f);

	// ダッシュ解除
	m_IsDash = false;

	// ガード解除
	m_IsGuard = false;
	m_GuardState = GuardState::None;

	// 死亡状態解除
	m_IsDead = false;

	// アニメーションを待機に戻す
	if (m_Animation)
	{
		m_Animation->Play(
			m_CurrentAnimSet->Get(AnimID::Idle),
			true
		);
	}
}