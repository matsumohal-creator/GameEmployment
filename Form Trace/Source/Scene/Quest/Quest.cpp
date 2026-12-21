#include "DxLib.h"
#include "Quest.h"
#include "../SceneManager.h"
#include "../../Input/Input.h"
#include "../../Enemy/EnemyManager.h"

namespace
{
    const char* GetEnemyDisplayName(int enemyType)
    {
        switch (enemyType)
        {
        case RED_ENEMY:
            return "レッドエネミー";

        case BLUE_ENEMY:
            return "ブルーエネミー";

        case TUTORIAL_ENEMY:
            return "ダミー人形";

        case HANNIBAL:
            return "ハンニバル";

        default:
            return "不明な敵";
        }
    }
}

Quest::Quest() : SceneBase()
{
	m_SelectIndex = 0;
	m_IsDataLoaded = false;
}

Quest::~Quest()
{
}

void Quest::Init()
{
	m_SelectIndex = 0;
}

void Quest::Load()
{
	// BINファイル読み込み
	m_IsDataLoaded = m_QuestDataManager.Load("Data/Quest/QuestData.bin");

	if (!m_IsDataLoaded)
	{
		printfDx("QuestData.binの読み込みに失敗しました。\n");
		return;
	}

	// クエストが存在するか確認
	if (m_QuestDataManager.GetQuestCount() <= 0)
	{
		m_IsDataLoaded = false;

		printfDx("クエストデータが存在しません。\n");
		return;
	}

	m_SelectIndex = 0;

    // ステージ画像を読み込む
    const std::vector<QuestData>& questList =
        m_QuestDataManager.GetQuestList();

    // 以前の画像が残っている場合は解放
    for (int handle : m_StageImageHandles)
    {
        if (handle >= 0)
        {
            DeleteGraph(handle);
        }
    }

    m_StageImageHandles.clear();

    // クエスト数分の画像ハンドルを用意
    m_StageImageHandles.resize(questList.size(), -1);

    for (int i = 0; i < static_cast<int>(questList.size()); i++)
    {
        const std::string& imagePath = questList[i].stageImagePath;

        // 画像パスが空なら読み込まない
        if (imagePath.empty())
        {
            continue;
        }

        m_StageImageHandles[i] = LoadGraph(imagePath.c_str());

        if (m_StageImageHandles[i] < 0)
        {
            printfDx("ステージ画像の読み込みに失敗しました: %s\n", imagePath.c_str());
        }
    }
}

void Quest::Start()
{
}

void Quest::Step()
{
	if (!m_IsDataLoaded)
	{
		return;
	}

	UpdateSelect();

	// Zキーでクエスト決定
	if (Input::IsTriggerKey(ACTION_JUMP))
	{
		// 選択中のクエストを取得
		const std::vector<QuestData>& questList = m_QuestDataManager.GetQuestList();
		const QuestData& selectedQuest = questList[m_SelectIndex];

		// 選択中のクエストをシーンマネージャーに設定
		SceneManager::GetInstance()->SetCurrentQuest(
			selectedQuest
		);

        // Loading終了後の遷移先をPLAYに設定
        SceneManager::GetInstance()->SetLoadingNextScene(PLAY);

		// ロードシーンへ遷移
		SceneManager::GetInstance()->ChangeScene(LOADING);
	}

	// ESCキーでタイトルへ戻る
	// 仮置き
	if (CheckHitKey(KEY_INPUT_ESCAPE))
	{
		SceneManager::GetInstance()->ChangeScene(TITLE);
	}
}

// クエスト選択の更新

void Quest::UpdateSelect()
{
	const int questCount =
		m_QuestDataManager.GetQuestCount();

	if (questCount <= 0)
	{
		return;
	}

	// 上
	if (Input::IsTriggerKey(ACTION_MOVE_UP))
	{
		m_SelectIndex--;

		if (m_SelectIndex < 0)
		{
			m_SelectIndex = questCount - 1;
		}
	}

	// 下
	if (Input::IsTriggerKey(ACTION_MOVE_DOWN))
	{
		m_SelectIndex++;

		if (m_SelectIndex >= questCount)
		{
			m_SelectIndex = 0;
		}
	}
}



void Quest::Update()
{
}


void Quest::Draw()
{
    const int white = GetColor(235, 240, 245);
    const int gold = GetColor(220, 185, 95);
    const int gray = GetColor(155, 170, 185);
    const int dark = GetColor(20, 30, 45);
    const int panel = GetColor(30, 43, 60);
    const int border = GetColor(75, 90, 110);

    // 背景
    DrawBox(0, 0, 1600, 900, dark, TRUE);

    // ヘッダー
    DrawBox(80, 45, 1520, 145, panel, TRUE);
    DrawBox(80, 45, 1520, 145, border, FALSE);

    DrawString(
        110, 65,
        "QUEST SELECT",
        gold
    );

    DrawString(
        110, 105,
        "クエスト選択",
        gray
    );

    // クエスト一覧パネル
    DrawBox(80, 180, 560, 800, panel, TRUE);
    DrawBox(80, 180, 560, 800, border, FALSE);

    // クエスト詳細パネル
    DrawBox(590, 180, 1520, 800, panel, TRUE);
    DrawBox(590, 180, 1520, 800, border, FALSE);

    // パネル見出し
    DrawString(110, 205, "QUEST LIST", gold);
    DrawString(620, 205, "QUEST INFORMATION", gold);

    // 見出しの下線
    DrawBox(110, 240, 530, 242, border, TRUE);
    DrawBox(620, 240, 1490, 242, border, TRUE);

    // データ読み込み失敗時
    if (!m_IsDataLoaded)
    {
        return;
    }

    DrawQuestList();
    DrawQuestDetail();

    // フッター
    DrawBox(80, 830, 1520, 875, panel, TRUE);
    DrawBox(80, 830, 1520, 875, border, FALSE);

    DrawString(110, 843, "UP / DOWN : 選択", white);
    DrawString(440, 843, "Z : 決定", white);
    DrawString(680, 843, "ESC : 戻る", white);
}

void Quest::DrawQuestList()
{
    const std::vector<QuestData>& questList = m_QuestDataManager.GetQuestList();

    const int white = GetColor(235, 240, 245);
    const int gray = GetColor(155, 170, 185);
    const int gold = GetColor(220, 185, 95);
    const int selectedColor = GetColor(55, 70, 90);
    const int borderColor = GetColor(220, 185, 95);

    const int startX = 100;
    const int startY = 265;
    const int itemHeight = 70;
    const int itemWidth = 440;

    for (int i = 0; i < m_QuestDataManager.GetQuestCount(); i++)
    {
        const int y = startY + i * itemHeight;

        // 選択中のクエスト
        if (i == m_SelectIndex)
        {
            DrawBox(startX, y, startX + itemWidth, y + 58, selectedColor, TRUE);
            DrawBox(startX, y, startX + itemWidth, y + 58, borderColor, FALSE);

            DrawString(startX + 15, y + 17, ">", gold);
        }

        // クエスト名
        DrawString(startX + 45, y + 17, questList[i].name.c_str(), white);

        // クエスト番号
        char questNumber[32];

        sprintf_s(questNumber, "QUEST %03d", static_cast<int>(questList[i].id) + 1);

        DrawString(startX + 300, y + 20, questNumber, gray);
    }
}

void Quest::DrawQuestDetail()
{
    const std::vector<QuestData>& questList = m_QuestDataManager.GetQuestList();

    if (m_SelectIndex < 0 || m_SelectIndex >= static_cast<int>(questList.size()))
    {
        return;
    }

    const QuestData& quest = questList[m_SelectIndex];

    const int white = GetColor(235, 240, 245);
    const int gray = GetColor(165, 180, 195);
    const int gold = GetColor(220, 185, 95);
    const int lineColor = GetColor(75, 90, 110);
    const int imageBack = GetColor(15, 23, 35);

    const int x = 640;
    int y = 270;

    // クエスト名
    DrawString(x, y, quest.name.c_str(), gold);

    y += 55;

    // 説明
    DrawString(x, y, "依頼文", gray);

    DrawString(
        x,
        y + 25,
        quest.description.c_str(),
        white
    );

    y += 75;

    DrawBox(640, y, 1470, y + 2, lineColor, TRUE);

    y += 20;

    // 最大残機
    DrawString(x, y, "最大残機", gray);

    char lifeText[32];

    sprintf_s(
        lifeText,
        "%d",
        quest.maxLife
    );

    DrawString(x + 250, y, lifeText, white);

    y += 40;

    // 達成条件
    DrawString(x, y, "達成条件", gray);

    std::string conditionText;

    switch (quest.condition.type)
    {
    case QUEST_CONDITION_NONE:
        conditionText = "達成条件なし";
        break;

    case QUEST_CONDITION_DEFEAT_ALL:
        conditionText = "敵を全滅させる";
        break;

    case QUEST_CONDITION_DEFEAT_COUNT:
        conditionText =
            "敵を " +
            std::to_string(quest.condition.targetCount) +
            " 体討伐する";
        break;

    case QUEST_CONDITION_DEFEAT_TARGET_TYPE:
        conditionText =
            GetEnemyDisplayName(quest.condition.targetEnemyType);

        conditionText +=
            " を " +
            std::to_string(quest.condition.targetCount) +
            " 体討伐する";
        break;

    default:
        conditionText = "不明な条件";
        break;
    }

    DrawString(
        x + 250,
        y,
        conditionText.c_str(),
        white
    );

    y += 40;

    DrawBox(640, y, 1470, y + 2, lineColor, TRUE);

    y += 15;

    // ステージ情報
    DrawString(x, y, "STAGE", gold);

    y += 30;

    // ステージ画像
    const int imageX = x;
    const int imageY = y;
    const int imageWidth = 400;
    const int imageHeight = 190;

    DrawBox(imageX, imageY, imageX + imageWidth, imageY + imageHeight, imageBack, TRUE);

    // 画像ハンドルが存在する場合
    if (m_SelectIndex < static_cast<int>(m_StageImageHandles.size()) &&
        m_StageImageHandles[m_SelectIndex] >= 0)
    {
        DrawExtendGraph(
            imageX,
            imageY,
            imageX + imageWidth,
            imageY + imageHeight,
            m_StageImageHandles[m_SelectIndex],
            TRUE
        );
    }
    else
    {
        DrawString(
            imageX + 145,
            imageY + 75,
            "画像なし",
            gray
        );
    }

    // ステージ名・敵一覧
    const int infoX = 1080;
    int infoY = y;

    DrawString(infoX, infoY, "ステージ名", gray);

    DrawString(
        infoX,
        infoY + 25,
        quest.stageName.c_str(),
        white
    );

    infoY += 65;

    DrawString(infoX, infoY, "出現する敵", gray);

    infoY += 30;

    // 敵一覧
    for (const QuestEnemyInfo& enemy : quest.enemies)
    {
        char enemyText[128];

        sprintf_s(
            enemyText,
            "%s  × %d",
            GetEnemyDisplayName(enemy.enemyType),
            enemy.count
        );

        DrawString(
            infoX,
            infoY,
            enemyText,
            white
        );

        infoY += 25;
    }

    // 敵が存在しない場合
    if (quest.enemies.empty())
    {
        DrawString(
            infoX,
            infoY,
            "敵の出現なし",
            gray
        );
    }
}


void Quest::Fin()
{
    // ステージ画像を解放
    for (int handle : m_StageImageHandles)
    {
        if (handle >= 0)
        {
            DeleteGraph(handle);
        }
    }

    m_StageImageHandles.clear();

    // クエストデータを解放
	m_QuestDataManager.Fin();
	m_IsDataLoaded = false;
}