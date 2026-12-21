#include "SceneManager.h"
#include "../Scene/Title/Title.h"
#include "../Scene/Quest/Quest.h"
#include "../Scene/Loading/Loading.h"
#include "../Scene/Play/Play.h"
#include "../Scene/Result/Result.h"
#include "../Sound/SoundManager.h"
#include "../Save/ConfigManager.h"
#include <cstdio>

SceneManager* SceneManager::m_Instance = nullptr;

SceneManager::SceneManager()
{
	m_NowScene = nullptr;
	m_State = SCENE_STATE_NONE;
	m_NextScene = SCENE_TYPE_NONE;

	m_CurrentQuest =
	{
		QUEST_TUTORIAL,
		"",
		"",
		""
	};

	for (int i = 0; i < SCENE_STATE_MAX; i++)
	{
		m_StateFunc[i] = nullptr;
	}
}

SceneManager::~SceneManager()
{
	Fin();
}

void SceneManager::Init()
{
	// 設定データ読み込み
	ConfigManager::Init();

	// サウンドマネージャー生成
	SoundManager::CreateInstance();

	// サウンド読み込み
	if (!SoundManager::GetInstance()->Load())
	{
		printfDx("SoundManagerの初期化に失敗しました。\n");
	}

	// 保存された音量設定を適用
	const ConfigData& config = ConfigManager::GetDataConst();

	// 関数ポインタ配列に各関数を設定
	m_StateFunc[INIT] = &SceneManager::InitScene;
	m_StateFunc[LOAD] = &SceneManager::LoadScene;
	m_StateFunc[START] = &SceneManager::StartScene;
	m_StateFunc[LOOP] = &SceneManager::LoopScene;
	m_StateFunc[FIN] = &SceneManager::FinScene;

	SoundManager* sound = SoundManager::GetInstance();

	if (sound)
	{
		sound->SetBGMVolume(config.bgmVolume * 255 / 100);
		sound->SetSEVolume(config.seVolume * 255 / 100);
	}

	// 最初のシーンを作成して初期化から開始
	CreateScene(TITLE);
	m_State = INIT;
}

void SceneManager::Update()
{
	// 関数ポインタ配列であれば１行で状態ごとの関数を呼べる
	(this->*m_StateFunc[m_State])();
}

void SceneManager::Fin()
{
	// シーンが残っていれば削除する
	if (m_NowScene)
	{
		delete m_NowScene;
		m_NowScene = nullptr;
	}

	// サウンドマネージャー解放
	SoundManager::DeleteInstance();
}

void SceneManager::ChangeScene(SceneType type)
{
	// Overlayをすべて閉じる
	m_OverlayManager.Clear();

	// 次のシーンを設定して終了状態へ
	m_NextScene = type;
	m_State = FIN;
}

// 現在選択されているクエストを設定
void SceneManager::SetCurrentQuest(const QuestData& quest)
{
	m_CurrentQuest = quest;
}

// 現在選択されているクエストを取得
// これでSceneManager::GetInstance()->SetCurrentQuest(quest);
// とすればQuestシーンで選択したクエストをPlayシーンに渡すことができる
const QuestData& SceneManager::GetCurrentQuest() const
{
	return m_CurrentQuest;
}

void SceneManager::InitScene()
{
	// シーンを初期化してロードへ
	m_NowScene->Init();
	m_State = LOAD;
}

void SceneManager::LoadScene()
{
	// ロードをしてスタートへ
	m_NowScene->Load();
	m_State = START;
}

void SceneManager::StartScene()
{
	// スタートしてループへ
	m_NowScene->Start();
	m_State = LOOP;
}

void SceneManager::LoopScene()
{
	// Overlayが開いていなければSceneを更新
	if (!m_OverlayManager.IsBlockingScene())
	{
		m_NowScene->Step();
	}

	// Step中にOverlayが開かれる可能性があるため再判定
	if (!m_OverlayManager.IsBlockingScene())
	{
		m_NowScene->Update();
	}

	// Sceneは常に描画
	m_NowScene->Draw();

	// Overlayの処理
	m_OverlayManager.Step();
	m_OverlayManager.Update();
	m_OverlayManager.Draw();
}

void SceneManager::FinScene()
{
	// シーンを終了する
	m_NowScene->Fin();

	// 終了したシーンを削除する
	if (m_NowScene)
	{
		delete m_NowScene;
		m_NowScene = nullptr;
	}

	// 次のシーンを生成する
	CreateScene(m_NextScene);

	// 初期化状態に戻す
	m_State = INIT;
}

void SceneManager::CreateScene(SceneType type)
{
	// 引数で渡されたシーンを生成して管理変数に保存する
	switch (type)
	{
	case TITLE:
		m_NowScene = new Title;
		break;

	case QUEST:
		m_NowScene = new Quest;
		break;

	case LOADING:
		m_NowScene = new Loading;
		break;

	case PLAY:
		m_NowScene = new Play;
		break;

	case CLEAR:
		m_NowScene = new Result;
		break;

	default:
		m_NowScene = nullptr;
		break;
	}
}
