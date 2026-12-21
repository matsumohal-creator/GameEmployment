#pragma once
#include "../SceneBase.h"
#include "../../Player/PlayerManager.h"
#include "../../UI/PlayerUID/PlayerHUD.h"
#include "../../UI/Minimap/Minimap.h"
#include "../../UI/QuestInfoHUD/QuestInfoHUD.h"
#include "../../UI/OperationGuide/OperationGuide.h"
#include "../../Attack/AttackDataManager.h"


// プレイヤーの状態を表す列挙型
enum class PlayerLifeState
{
	Normal,
	Dead,
	Failed
};

// クエストクリア演出の状態
enum class ClearSequenceState
{
	None,           // 通常プレイ
	CameraShow,     // クリアカメラで敵を撮影
	ClearSequence,  // 操作停止・QUEST CLEAR表示
	FadeOut,        // 暗転
	Finished
};

class Play : public SceneBase
{
public:
	Play();
	~Play();

public:
	void Init() override;
	void Load() override;
	void Start() override;
	void Step() override;
	void Update() override;
	void Draw() override;
	void Fin() override;

private:
	// クエストクリア判定
	void CheckClearCondition();

	// プレイヤー死亡処理
	void CheckPlayerDeath();

	// プレイヤー復帰処理
	void UpdatePlayerRespawn();

	// クエスト条件を満たしたか判定
	bool IsQuestConditionSatisfied() const;

	// クエスト失敗処理
	void UpdateQuestFailed();

	ClearSequenceState m_ClearSequenceState;
	int m_ClearCameraTimer;
	void StartClearSequence();
	void UpdateClearSequence();

private:
	// プレイヤー復帰ステート
	PlayerLifeState m_PlayerLifeState;
	int m_DeathTimer; // プレイヤー死亡後の復帰までのタイマー
	// プレイヤー復帰位置
	VECTOR m_RespawnPos;
	// 残り残機
	int m_RemainingLife;
	// クエスト失敗後の待機タイマー
	int m_FailedTimer;
	// クリア演出の経過時間
	int m_ClearSequenceTimer;
	// クリア帯の表示幅を取得する関数
	float GetClearBandWidth() const;
	// クリア演出の描画
	void DrawClearSequence();
	// クリア演出の暗転タイマー
	int m_ClearFadeTimer;

private:
	PlayerHUD m_PlayerHUD;
	Minimap m_Minimap;
	QuestInfoHUD m_QuestInfoHUD;
	OperationGuide m_OperationGuide;
};