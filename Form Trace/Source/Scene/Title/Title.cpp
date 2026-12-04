#include "DxLib.h"
#include "Title.h"
#include "../SceneManager.h"
#include "../../Input/Input.h"
#include "../../Sound/SoundManager.h"

Title::Title() : SceneBase(), m_SelectedMenuIndex(0)
{
}

Title::~Title()
{
}

void Title::Init()
{
    m_SelectedMenuIndex = 0;
}

void Title::Load()
{
}

void Title::Start()
{
    // BGM再生
    SoundManager* sound = SoundManager::GetInstance();

    if (sound)
    {
        sound->PlayBGM(BGMType::Title);
    }
}

void Title::Step()
{
    // 上下移動
    if (Input::IsTriggerKey(ACTION_MOVE_UP))
    {
        m_SelectedMenuIndex--;

        if (m_SelectedMenuIndex < 0)
        {
            m_SelectedMenuIndex =
                static_cast<int>(MenuItem::Max) - 1;
        }
    }

    if (Input::IsTriggerKey(ACTION_MOVE_DOWN))
    {
        m_SelectedMenuIndex++;

        if (m_SelectedMenuIndex >=
            static_cast<int>(MenuItem::Max))
        {
            m_SelectedMenuIndex = 0;
        }
    }

    // 決定
    if (Input::IsTriggerKey(ACTION_JUMP))
    {
        switch (static_cast<MenuItem>(m_SelectedMenuIndex))
        {
        case MenuItem::GameStart:
            SceneManager::GetInstance()->ChangeScene(QUEST);
            break;

        case MenuItem::Option:
            SceneManager::GetInstance()
                ->GetOverlayManager()
                ->OpenOption();
            break;

        case MenuItem::Exit:
            // 終了処理は後ほど実装
            printfDx("Exit selected\n");
            break;

        default:
            break;
        }
    }
}

void Title::Update()
{
}

void Title::Draw()
{
    // タイトル
    DrawString(0, 0, "タイトルシーン", GetColor(255, 255, 255));

    static const char* menuNames[] =
    {
        "GAME START",
        "OPTION",
        "EXIT"
    };

    const int startX = 700;
    const int startY = 400;
    const int interval = 70;

    for (int i = 0; i < static_cast<int>(MenuItem::Max); i++)
    {
        int y = startY + i * interval;

        bool selected = (m_SelectedMenuIndex == i);

        unsigned int color = GetColor(180, 180, 180);

        if (selected)
        {
            color = GetColor(255, 220, 100);

            // 選択中の項目にカーソルを表示
            DrawString(
                startX - 40,
                y,
                ">",
                color
            );
        }

        DrawExtendString(
            startX,
            y,
            1.8,
            1.8,
            menuNames[i],
            color
        );
    }
}

void Title::Fin()
{
}