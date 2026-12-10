#pragma once
#include "../SceneBase.h"
#include "QuestData.h"
#include "QuestDataManager.h"
#include <vector>

class Quest : public SceneBase
{
public:
	Quest();
	~Quest();

public:
	void Init() override;
	void Load() override;
	void Start() override;
	void Step() override;
	void Update() override;
	void Draw() override;
	void Fin() override;

private:
	void UpdateSelect();
	void DrawQuestList();
	void DrawQuestDetail();

private:
	// クエストデータ管理
	QuestDataManager m_QuestDataManager;

	// 現在選択しているクエスト
	int m_SelectIndex;

	// データ読み込み成功フラグ
	bool m_IsDataLoaded;

	// ステージ画像ハンドル
	std::vector<int> m_StageImageHandles;
};