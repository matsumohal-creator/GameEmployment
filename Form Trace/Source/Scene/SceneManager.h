#pragma once
#include "SceneBase.h"
#include "SceneParameter.h"
#include "Quest/QuestData.h"
#include "../Overlay/OverlayManager.h"

class SceneManager
{
public:
	SceneManager();
	virtual ~SceneManager();

public:
	static void CreateInstance() { if (!m_Instance) m_Instance = new SceneManager; }
	static SceneManager* GetInstance() { return m_Instance; }
	static void DeleteInstance()
	{
		if (m_Instance)
		{
			delete m_Instance;
			m_Instance = nullptr;
		}
	}

public:
	void Init();
	void Update();
	void Fin();

	void ChangeScene(SceneType type);

	// 現在選択されているクエストを設定
	void SetCurrentQuest(const QuestData& quest);

	// 現在選択されているクエストを取得
	const QuestData& GetCurrentQuest() const;

	// OverlayManagerを取得
	OverlayManager* GetOverlayManager()
	{
		return &m_OverlayManager;
	}

	// Loading終了後の遷移先を設定
	void SetLoadingNextScene(SceneType type)
	{
		m_LoadingNextScene = type;
	}

	// Loading終了後の遷移先を取得
	SceneType GetLoadingNextScene() const
	{
		return m_LoadingNextScene;
	}

	// 以下の関数は外部から呼ぶことはないのでprivate
private:
	void InitScene();
	void LoadScene();
	void StartScene();
	void LoopScene();
	void FinScene();

	void CreateScene(SceneType type);

private:
	static SceneManager* m_Instance;

	// 現在動いているシーン
	SceneBase* m_NowScene;

	// 現在の状態
	SceneState m_State;

	// 次に遷移するシーン
	SceneType m_NextScene;

	// 現在選択されているクエスト
	QuestData m_CurrentQuest;

	// 状態ごとの関数を呼ぶ関数ポインタ配列
	void (SceneManager::* m_StateFunc[SCENE_STATE_MAX])(void);

	// Loading終了後の遷移先
	SceneType m_LoadingNextScene;

private:
	OverlayManager m_OverlayManager;
};
