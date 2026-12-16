#pragma once
#include "EnemyBase.h"
#include <list>
#include <vector>

enum EnemyType
{
	RED_ENEMY,
	BLUE_ENEMY,
	TUTORIAL_ENEMY,
	HANNIBAL,
	ENEMY_TYPE_MAX,
	ENEMY_TYPE_NONE = -1
};

class EnemyManager
{
public:
	EnemyManager();
	~EnemyManager();

public:
	static void CreateInstance() { if (!m_Instance) m_Instance = new EnemyManager; }
	static EnemyManager* GetInstance() { return m_Instance; }
	static void DeleteInstance() { if (m_Instance)delete m_Instance; m_Instance = nullptr; }

public:
	void Init();
	void Load();
	void Start();
	void Step();
	void Update();
	void Draw();
	void Fin();

	// プレイヤーの死亡時に敵のステートをリセットする処理を行う関数
	void ResetEnemiesForPlayerDeath();
public:
	EnemyBase* CreateEnemy(int id);
	EnemyBase* CreateEnemy(int id, VECTOR pos, VECTOR rot, VECTOR scale);
	EnemyBase* GetEnemy(int index);

	const std::list<EnemyBase*>& GetEnemyList() const
	{
		return m_EnemyList;
	}

	// プレイヤーの変身用モデルハンドルを取得する
	int GetTransformModelHandle(EnemyType type) const;

	// 逃亡ポイントを設定
	void SetEscapePoints(const std::vector<VECTOR>& points);

	// 敵が撃破されたときに呼び出す
	void NotifyEnemyDefeated(EnemyBase* enemy);

	// 最後に撃破された敵を取得
	EnemyBase* GetLastDefeatedEnemy() const
	{
		return m_LastDefeatedEnemy;
	}

private:
	static EnemyManager* m_Instance;

	// クローン元のエネミーを管理する配列
	EnemyBase* m_OriginalEnemy[ENEMY_TYPE_MAX];

	// プレイヤーの変身専用モデルを管理する配列
	int m_TransformModel[ENEMY_TYPE_MAX];

	// C++標準ライブラリのリストクラス
	// リストによる管理が簡単にできる
	std::list<EnemyBase*> m_EnemyList;

	// ステージに配置された逃亡ポイント
	std::vector<VECTOR> m_EscapePoints;

	// 最後に撃破された敵
	EnemyBase* m_LastDefeatedEnemy;
};