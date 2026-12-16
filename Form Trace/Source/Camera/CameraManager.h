#pragma once
#include "CameraBase.h"

// カメラの種類
enum CameraType
{
	CAMERA,         // 通常カメラ
	CAMERA_CLEAR,   // クリア演出用カメラ
	CAMERA_TYPE_MAX,
	CAMERA_NONE = -1,
};

// プレイヤーオブジェクト管理クラス
class CameraManager
{
public:
	CameraManager();	// コンストラクタ
	~CameraManager();	// デストラクタ

public:
	static void CreateInstance() { if (!m_Instance) m_Instance = new CameraManager; }
	static CameraManager* GetInstance() { return m_Instance; }
	static void DeleteInstance() { if (m_Instance) delete m_Instance; m_Instance = nullptr; }

public:
	void Init();	// 初期化
	void Load();	// ロード
	void Start();	// 開始
	void Step();	// ステップ
	void Update();	// 更新
	void Draw();	// 描画
	void Fin();		// 終了

public:
	void CreateCamera(CameraType type);

	CameraBase* GetCamera(CameraType type)
	{
		if (type < 0 || type >= CAMERA_TYPE_MAX) return nullptr;
		return m_Camera[type];
	}

	// アクティブカメラを変更
	void SetActiveCamera(CameraType type);

	// 現在のアクティブカメラを取得
	CameraType GetActiveCamera() const { return m_ActiveCamera; }

private:
	static CameraManager* m_Instance;
	// CameraBaseのポインタで管理することができる
	CameraBase* m_Camera[CAMERA_TYPE_MAX];

	// 現在使用しているカメラ
	CameraType m_ActiveCamera;
};
