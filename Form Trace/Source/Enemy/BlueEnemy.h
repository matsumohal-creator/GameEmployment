#pragma once
#include "EnemyBase.h"

// BlueEnemy固有の攻撃状態
enum BlueEnemyState
{
	BLUE_ACTION_NONE,
	BLUE_ATTACK_FIREBALL,
	BLUE_ATTACK_BREATH
};

class BlueEnemy : public EnemyBase
{
public:
	BlueEnemy();
	~BlueEnemy();

public:
	void Init() override;
	void Load() override;
	void Start() override;
	void Step() override;

	// Playerの死亡時に敵のステートをリセットする処理を行う関数
	void ResetForPlayerDeath() override;

	// 複製、量産するためのクローン関数
	EnemyBase* Clone() override;

private:
	// 固有攻撃
	void FireBallAttack();
	void BreathAttack();

	// 攻撃開始
	void StartFireBallAttack();
	void StartBreathAttack();

	// 攻撃中かどうか
	bool IsAttackAction() const override;

	// AI用の向きをプレイヤーに向ける処理
	void TurnToPlayer();
	bool IsFacingPlayer(float angle) const;

	BlueEnemyState m_Action;
	int m_StateFrame;
	bool m_HasAttackHit;
	float m_FaceRot;

	int m_FireBallCoolTime; // FireBallのクールタイム
	int m_BreathCoolTime;   // Breathのクールタイム
};