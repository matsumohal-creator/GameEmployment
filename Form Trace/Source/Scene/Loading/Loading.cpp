#include "DxLib.h"
#include "Loading.h"
#include "../SceneManager.h"
#include "../../StageObject/StageObjectManager.h"
#include <cstring>

// まだ非同期ロードなどは行っていない。
// 現在はLoadingシーンのLoad()中に
// ステージモデルをロードする。

namespace
{
	constexpr int SCREEN_WIDTH = 1600;
	constexpr int SCREEN_HEIGHT = 900;

	// ロード時間
	constexpr int LOADING_DURATION = 60;

	// ロードバーのサイズ
	constexpr int BAR_X = 450;
	constexpr int BAR_Y = 700;
	constexpr int BAR_WIDTH = 700;
	constexpr int BAR_HEIGHT = 10;

	// Tips
	const char* LOADING_TIPS[] =
	{
		"敵の攻撃をよく観察し、攻撃のタイミングを見極めましょう。",
		"敵との距離を意識することで、攻撃を回避しやすくなります。",
		"変身中は通常時よりも強力な攻撃を繰り出すことができます。",
		"敵の攻撃に合わせて回避やガードを活用しましょう。"
	};

	constexpr int TIP_COUNT =
		sizeof(LOADING_TIPS) / sizeof(LOADING_TIPS[0]);
}

Loading::Loading() : SceneBase()
{
	m_Frame = 0;
	m_TipIndex = 0;
}

Loading::~Loading()
{
}

void Loading::Init()
{
	m_Frame = 0;

	// 表示するTipsをランダムに選択
	m_TipIndex = GetRand(TIP_COUNT - 1);

	// PLAYへ移行する場合のみステージオブジェクトを準備
	if (SceneManager::GetInstance()->GetLoadingNextScene() != PLAY)
	{
		return;
	}

	StageObjectManager::CreateInstance();

	StageObjectManager* stageObjectManager = StageObjectManager::GetInstance();

	if (stageObjectManager)
	{
		stageObjectManager->Init();
	}
}

void Loading::Load()
{
	// PLAY以外へ移行する場合はステージロード不要のため返す
	if (SceneManager::GetInstance()->GetLoadingNextScene() != PLAY)
	{
		return;
	}

	const QuestData& quest = SceneManager::GetInstance()->GetCurrentQuest();

	StageObjectManager* stageObjectManager = StageObjectManager::GetInstance();

	if (!stageObjectManager)
	{
		return;
	}

	stageObjectManager->Load(quest.id);
}

void Loading::Start()
{
	m_Frame = 0;
}

void Loading::Step()
{
	m_Frame++;

	// 約1秒経過したら指定されたシーンへ
	if (m_Frame >= LOADING_DURATION)
	{
		SceneType nextScene =
			SceneManager::GetInstance()->GetLoadingNextScene();

		// 次回の通常ロードに備えてPLAYに戻す
		SceneManager::GetInstance()->SetLoadingNextScene(PLAY);

		SceneManager::GetInstance()->ChangeScene(nextScene);
	}
}

void Loading::Update()
{
}

void Loading::Draw()
{
	DrawBackground();
	DrawLoadingUI();
	DrawTips();
}

void Loading::Fin()
{
}

void Loading::DrawBackground()
{
	// 背景
	DrawBox(
		0, 0,
		SCREEN_WIDTH, SCREEN_HEIGHT,
		GetColor(12, 16, 23),
		TRUE
	);

	// 上部の装飾ライン
	DrawBox(
		0, 0,
		SCREEN_WIDTH, 3,
		GetColor(180, 145, 75),
		TRUE
	);

	// 左右の装飾ライン
	DrawBox(
		0, 0,
		5, SCREEN_HEIGHT,
		GetColor(180, 145, 75),
		TRUE
	);

	DrawBox(
		SCREEN_WIDTH - 5, 0,
		SCREEN_WIDTH, SCREEN_HEIGHT,
		GetColor(180, 145, 75),
		TRUE
	);

	// 背景の薄い装飾線
	DrawLine(
		0, 600,
		SCREEN_WIDTH, 600,
		GetColor(35, 43, 54)
	);
}

void Loading::DrawLoadingUI()
{
	int white = GetColor(240, 240, 240);
	int gray = GetColor(150, 160, 175);
	int gold = GetColor(210, 175, 100);

	// 左上のゲームタイトル
	DrawString(70, 55, "GAME TITLE", gold);
	DrawString(70, 85, "MISSION SYSTEM", gray);

	// 中央のロードタイトル
	const char* title = "QUEST LOADING";

	int titleWidth = GetDrawStringWidth(title, strlen(title));

	DrawString(
		(SCREEN_WIDTH - titleWidth) / 2,
		300,
		title,
		white
	);

	const char* subTitle = "Preparing for deployment...";

	int subWidth = GetDrawStringWidth(subTitle, strlen(subTitle));

	DrawString(
		(SCREEN_WIDTH - subWidth) / 2,
		340,
		subTitle,
		gray
	);

	// 進捗率
	float progress = (float)m_Frame / LOADING_DURATION;

	if (progress > 1.0f)
	{
		progress = 1.0f;
	}

	int percent = (int)(progress * 100.0f);

	char progressText[32];

	sprintf_s(progressText, "%d%%", percent);

	int percentWidth = GetDrawStringWidth(
		progressText,
		strlen(progressText)
	);

	// ロードバーを画面下部へ配置
	DrawString(
		BAR_X + BAR_WIDTH - percentWidth,
		740,
		progressText,
		white
	);

	// 進捗バー背景
	DrawBox(
		BAR_X,
		780,
		BAR_X + BAR_WIDTH,
		780 + BAR_HEIGHT,
		GetColor(45, 52, 63),
		TRUE
	);

	// 進捗バー本体
	int currentWidth = (int)(BAR_WIDTH * progress);

	DrawBox(
		BAR_X,
		780,
		BAR_X + currentWidth,
		780 + BAR_HEIGHT,
		gold,
		TRUE
	);

	// 進捗バー枠線
	DrawBox(
		BAR_X,
		780,
		BAR_X + BAR_WIDTH,
		780 + BAR_HEIGHT,
		GetColor(100, 105, 115),
		FALSE
	);

	DrawString(
		BAR_X,
		805,
		"PLEASE WAIT",
		gray
	);
}

void Loading::DrawTips()
{
	int white = GetColor(220, 220, 220);
	int gray = GetColor(150, 160, 175);
	int gold = GetColor(210, 175, 100);

	// Tips見出し
	const char* title = "TIP";

	int titleWidth = GetDrawStringWidth(
		title,
		strlen(title)
	);

	DrawString(
		(SCREEN_WIDTH - titleWidth) / 2,
		440,
		title,
		gold
	);

	// Tips本文
	const char* tip = LOADING_TIPS[m_TipIndex];

	int tipWidth = GetDrawStringWidth(
		tip,
		strlen(tip)
	);

	DrawString(
		(SCREEN_WIDTH - tipWidth) / 2,
		480,
		tip,
		white
	);

	// 補足表示
	const char* subText = "GAMEPLAY INFORMATION";

	int subWidth = GetDrawStringWidth(
		subText,
		strlen(subText)
	);

	DrawString(
		(SCREEN_WIDTH - subWidth) / 2,
		520,
		subText,
		gray
	);
}