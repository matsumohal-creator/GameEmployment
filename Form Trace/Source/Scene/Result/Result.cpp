#include "DxLib.h"
#include "Result.h"
#include "../SceneManager.h"
#include "../../Input/Input.h"
#include <cstring>

namespace
{
	constexpr int SCREEN_WIDTH = 1600;
	constexpr int SCREEN_HEIGHT = 900;

	// 背景色
	const int COLOR_BACKGROUND1 = GetColor(12, 16, 23);
	const int COLOR_PANEL = GetColor(22, 29, 39);

	// 文字色
	const int COLOR_WHITE = GetColor(240, 240, 240);
	const int COLOR_GRAY = GetColor(150, 160, 175);
	const int COLOR_GOLD = GetColor(210, 175, 100);
	const int COLOR_RED = GetColor(205, 90, 90);

	// パネルの位置
	constexpr int PANEL_LEFT = 350;
	constexpr int PANEL_TOP = 430;
	constexpr int PANEL_RIGHT = 1250;
	constexpr int PANEL_BOTTOM = 650;
}

Result::Result() : SceneBase()
{
	m_ResultType = ResultType::Clear;
}

Result::~Result()
{
}

void Result::SetResultType(ResultType type)
{
	m_ResultType = type;
}

void Result::Init()
{
}

void Result::Load()
{
}

void Result::Start()
{
}

void Result::Step()
{
	// Zキーでクエスト選択へ
	if (Input::IsTriggerKey(ACTION_JUMP))
	{
		SceneManager::GetInstance()->ChangeScene(QUEST);
	}

	// ESCキーでタイトルへ戻る
	if (CheckHitKey(KEY_INPUT_ESCAPE))
	{
		SceneManager::GetInstance()->ChangeScene(TITLE);
	}
}

void Result::Update()
{
}

void Result::Draw()
{
    DrawBackground();
    DrawHeader();
    DrawResultTitle();
    DrawQuestInfo();
    DrawOperationGuide();
}

void Result::Fin()
{
}

void Result::DrawBackground()
{
    // 背景
    DrawBox(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_BACKGROUND1, TRUE);

    // 上下の装飾ライン
    DrawBox(0, 0, SCREEN_WIDTH, 3, COLOR_GOLD, TRUE);

	// 下の装飾ライン
    DrawBox(0, SCREEN_HEIGHT - 3, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_GOLD, TRUE);

    // 左右の装飾ライン
    DrawBox(0, 0, 5, SCREEN_HEIGHT, COLOR_GOLD, TRUE);
    DrawBox(SCREEN_WIDTH - 5, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_GOLD, TRUE);

    // 中央の情報パネル
    DrawBox(PANEL_LEFT, PANEL_TOP, PANEL_RIGHT, PANEL_BOTTOM, COLOR_PANEL, TRUE);

    // パネルの枠線
    DrawBox(PANEL_LEFT, PANEL_TOP, PANEL_RIGHT, PANEL_BOTTOM, GetColor(75, 85, 100), FALSE);

    // パネル上部のアクセント
    DrawBox(PANEL_LEFT, PANEL_TOP, PANEL_RIGHT, PANEL_TOP + 3, COLOR_GOLD, TRUE);
}

void Result::DrawHeader()
{
    DrawString(70, 55, "MISSION RESULT", COLOR_GOLD);

    DrawString(70, 85, "BATTLE REPORT", COLOR_GRAY);
}

void Result::DrawResultTitle()
{
    const char* title;
    const char* subTitle;
    int titleColor;

    if (m_ResultType == ResultType::Clear)
    {
        title = "QUEST CLEAR";
        subTitle = "MISSION COMPLETED";
        titleColor = COLOR_GOLD;
    }
    else
    {
        title = "QUEST FAILED";
        subTitle = "MISSION FAILED";
        titleColor = COLOR_RED;
    }

    // メインタイトルを中央揃え
    int titleWidth = GetDrawStringWidth(title, (int)strlen(title));

    DrawString((SCREEN_WIDTH - titleWidth) / 2, 260, title, titleColor);

    // サブタイトルを中央揃え
    int subWidth = GetDrawStringWidth(subTitle, (int)strlen(subTitle));

    DrawString((SCREEN_WIDTH - subWidth) / 2, 305, subTitle, COLOR_GRAY);
}

void Result::DrawQuestInfo()
{
    const QuestData& quest = SceneManager::GetInstance()->GetCurrentQuest();

    DrawString(PANEL_LEFT + 40, PANEL_TOP + 35, "QUEST INFORMATION",COLOR_GOLD);

    // 区切り線
    DrawLine(PANEL_LEFT + 40, PANEL_TOP + 70, PANEL_RIGHT - 40, PANEL_TOP + 70, GetColor(75, 85, 100));

    // クエスト名
    DrawString(PANEL_LEFT + 40, PANEL_TOP + 100, "QUEST NAME", COLOR_GRAY);

    DrawString(PANEL_LEFT + 250, PANEL_TOP + 100, quest.name.c_str(), COLOR_WHITE);
}

void Result::DrawOperationGuide()
{
    const char* questText = "Z : QUEST SELECT";
    const char* titleText = "ESC : TITLE";

    int questWidth = GetDrawStringWidth(questText, (int)strlen(questText));

    int titleWidth = GetDrawStringWidth(titleText, (int)strlen(titleText));

    DrawString((SCREEN_WIDTH - questWidth) / 2, 760, questText, COLOR_WHITE);

    DrawString((SCREEN_WIDTH - titleWidth) / 2, 800, titleText, COLOR_GRAY);
}