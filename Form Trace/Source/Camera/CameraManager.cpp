#include "CameraManager.h"
#include "Camera.h"
#include "ClearCamera.h"

// 静的変数の初期化
CameraManager* CameraManager::m_Instance = nullptr;

// コンストラクタ
CameraManager::CameraManager()
{
	// 生成されていなければnullptr
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		m_Camera[i] = nullptr;
	}
	m_ActiveCamera = CAMERA;
}

// デストラクタ
CameraManager::~CameraManager()
{
	// 削除時の後始末忘れを防止する
	Fin();
}

void CameraManager::CreateCamera(CameraType type)
{
	switch (type)
	{
		case CAMERA:
			if (m_Camera[CAMERA] == nullptr)
			{
				m_Camera[CAMERA] = new Camera;
			}
			break;

		case CAMERA_CLEAR:
			if (m_Camera[CAMERA_CLEAR] == nullptr)
			{
				m_Camera[CAMERA_CLEAR] = new ClearCamera;
			}
			break;

		default:
			break;
	}
}

void CameraManager::Init()
{
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];
		if (camera)
		{
			camera->Init();
		}
	}
}

void CameraManager::Load()
{
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];
		if (camera)
		{
			camera->Load();
		}
	}
}

void CameraManager::Start()
{
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];
		if (camera)
		{
			camera->Start();
		}
	}
}

void CameraManager::Step()
{
	if (m_ActiveCamera < 0 || m_ActiveCamera >= CAMERA_TYPE_MAX)
		return;

	CameraBase* camera = m_Camera[m_ActiveCamera];

	if (camera)
	{
		camera->Step();
	}
}

void CameraManager::Update()
{
	// すべてのカメラの位置・注視点を更新
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];

		if (camera)
		{
			camera->Update();
		}
	}

	// アクティブカメラだけを画面に反映
	if (m_ActiveCamera < 0 || m_ActiveCamera >= CAMERA_TYPE_MAX)
		return;

	CameraBase* activeCamera = m_Camera[m_ActiveCamera];

	if (activeCamera)
	{
		SetCameraPositionAndTargetAndUpVec(
			activeCamera->GetPos(),
			activeCamera->GetTarget(),
			activeCamera->GetUpVec()
		);
	}
}

void CameraManager::Draw()
{
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];
		if (camera)
		{
			camera->Draw();
		}
	}
}

void CameraManager::Fin()
{
	for (int i = 0; i < CAMERA_TYPE_MAX; i++)
	{
		CameraBase* camera = m_Camera[i];
		if (camera)
		{
			delete camera;
			m_Camera[i] = nullptr;
		}
	}
	m_ActiveCamera = CAMERA;
}

void CameraManager::SetActiveCamera(CameraType type)
{
	if (type < 0 || type >= CAMERA_TYPE_MAX)
	{
		return;
	}

	if (m_Camera[type] == nullptr)
	{
		return;
	}

	m_ActiveCamera = type;
}
