#include "DxLib.h"
#include "Option.h"
#include "../../Input/Input.h"
#include "../../Sound/SoundManager.h"
#include "../OverlayManager.h"
#include "../../Save/ConfigManager.h"
namespace
{
    // 拡大文字描画
    void DrawUIString(int x, int y, const char* text, unsigned int color, double scale = 1.5)
    {
        DrawExtendString(x, y, scale, scale, text, color);
    }
}

Option::Option(OverlayManager* manager)
    : m_OverlayManager(manager),
    m_FocusPanel(FocusPanel::Category),
    m_SelectedCategory(0),
    m_SelectedAudioItem(0),
    m_BGMVolume(100),
    m_SEVolume(100)
{
}

Option::~Option()
{
}

void Option::Init()
{
    // 保存されている設定値を取得
    const ConfigData& config = ConfigManager::GetDataConst();

    m_BGMVolume = config.bgmVolume;
    m_SEVolume = config.seVolume;

    // 初期選択状態
    m_FocusPanel = FocusPanel::Category;
    m_SelectedCategory = 0;
    m_SelectedAudioItem = 0;

    // SoundManagerにも設定を反映
    ApplyVolume();
}

void Option::Step()
{
    // キャンセル操作
    if (Input::IsTriggerKey(ACTION_CANCEL))
    {
        if (m_FocusPanel == FocusPanel::Content)
        {
            // 設定内容からカテゴリー選択へ戻る
            m_FocusPanel = FocusPanel::Category;
        }
        else
        {
            // カテゴリー選択中ならOptionを閉じる
            if (m_OverlayManager)
            {
                m_OverlayManager->RequestPop();
            }
        }

        return;
    }

    // カテゴリー選択
    if (m_FocusPanel == FocusPanel::Category)
    {
        if (Input::IsTriggerKey(ACTION_MOVE_UP))
        {
            m_SelectedCategory--;

            if (m_SelectedCategory < 0)
            {
                m_SelectedCategory =
                    static_cast<int>(OptionCategory::Max) - 1;
            }
        }

        if (Input::IsTriggerKey(ACTION_MOVE_DOWN))
        {
            m_SelectedCategory++;

            if (m_SelectedCategory >=
                static_cast<int>(OptionCategory::Max))
            {
                m_SelectedCategory = 0;
            }
        }

        // Zキーで設定内容へ移動
        if (Input::IsTriggerKey(ACTION_JUMP))
        {
            m_FocusPanel = FocusPanel::Content;
            m_SelectedAudioItem = 0;
        }

        return;
    }

    // 設定内容選択中
    // 現在Audioカテゴリーの場合のみ操作可能
    if (static_cast<OptionCategory>(m_SelectedCategory)
        != OptionCategory::Audio)
    {
        return;
    }

    // 設定項目の選択
    if (Input::IsTriggerKey(ACTION_MOVE_UP))
    {
        m_SelectedAudioItem--;

        if (m_SelectedAudioItem < 0)
        {
            m_SelectedAudioItem =
                static_cast<int>(AudioItem::Max) - 1;
        }
    }

    if (Input::IsTriggerKey(ACTION_MOVE_DOWN))
    {
        m_SelectedAudioItem++;

        if (m_SelectedAudioItem >=
            static_cast<int>(AudioItem::Max))
        {
            m_SelectedAudioItem = 0;
        }
    }

    // 音量の変更
    if (Input::IsTriggerKey(ACTION_MOVE_LEFT))
    {
        ChangeVolume(-5);
    }

    if (Input::IsTriggerKey(ACTION_MOVE_RIGHT))
    {
        ChangeVolume(5);
    }
}

void Option::Update()
{
}

void Option::Draw()
{
    // 背景を暗くする
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 190);
    DrawBox(0, 0, 1600, 900, COLOR_BACKGROUND, TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // メインパネル
    DrawBox(220, 110, 1380, 790, GetColor(24, 28, 38), TRUE);

    // タイトル
    DrawUIString(280, 155, "OPTION", GetColor(235, 238, 245), 2.5);

    // 区切り線
    DrawLine(280, 225, 1320, 225, GetColor(145, 155, 175));

    // 左右のパネル
    DrawBox(270, 255, 590, 710, GetColor(10, 12, 18), TRUE);
    DrawBox(620, 255, 1330, 710, GetColor(10, 12, 18), TRUE);

    // 左右の内容を描画
    DrawCategory();
    DrawContent();

    // 下部の操作説明
    DrawLine(270, 735, 1330, 735, GetColor(145, 155, 175));

    if (m_FocusPanel == FocusPanel::Category)
    {
        DrawUIString(
            290, 755,
            "UP / DOWN : SELECT CATEGORY",
            GetColor(145, 155, 175), 1.2);

        DrawUIString(
            850, 755,
            "Z : OPEN     X : CLOSE",
            GetColor(235, 238, 245), 1.2);
    }
    else
    {
        DrawUIString(
            290, 755,
            "UP / DOWN : SELECT ITEM",
            GetColor(145, 155, 175), 1.2);

        DrawUIString(
            850, 755,
            "LEFT / RIGHT : CHANGE     X : BACK",
            GetColor(235, 238, 245), 1.2);
    }
}

void Option::Fin()
{
}

void Option::ChangeVolume(int amount)
{
    // 変更前の音量を保存
    int previousBGM = m_BGMVolume;
    int previousSE = m_SEVolume;

    switch (static_cast<OptionCategory>(m_SelectedCategory))
    {
    case OptionCategory::Audio:
        switch (static_cast<AudioItem>(m_SelectedAudioItem))
        {
        case AudioItem::BGMVolume:
            m_BGMVolume += amount;
            break;

        case AudioItem::SEVolume:
            m_SEVolume += amount;
            break;

        default:
            return;
        }
        break;

    default:
        return;
    }

    // 0～100に制限
    if (m_BGMVolume < 0)
        m_BGMVolume = 0;

    if (m_BGMVolume > 100)
        m_BGMVolume = 100;

    if (m_SEVolume < 0)
        m_SEVolume = 0;

    if (m_SEVolume > 100)
        m_SEVolume = 100;

    // 値が変わっていなければ保存しない
    if (previousBGM == m_BGMVolume &&
        previousSE == m_SEVolume)
    {
        return;
    }

    // ConfigDataに変更内容を反映
    ConfigData& config = ConfigManager::GetData();

    config.bgmVolume = m_BGMVolume;
    config.seVolume = m_SEVolume;

    // 設定をファイルに保存
    if (!ConfigManager::Save())
    {
        printfDx("ConfigManagerの保存に失敗しました。\n");
    }

    // SoundManagerに音量を反映
    ApplyVolume();
}

void Option::ApplyVolume()
{
    SoundManager* sound = SoundManager::GetInstance();

    if (!sound)
        return;

    // 0～100%を0～255に変換
    sound->SetBGMVolume(m_BGMVolume * 255 / 100);
    sound->SetSEVolume(m_SEVolume * 255 / 100);
}

// カテゴリー描画
void Option::DrawCategory()
{
    static const char* categoryNames[] =
    {
        "AUDIO",
        "CONTROL",
        "GRAPHICS",
        "GAMEPLAY"
    };

    DrawUIString(300, 275, "CATEGORY", GetColor(145, 155, 175), 1.2);

    const int startY = 335;
    const int itemHeight = 75;
    const int interval = 90;

    for (int i = 0; i < static_cast<int>(OptionCategory::Max); i++)
    {
        int y = startY + i * interval;

        bool selected = (m_SelectedCategory == i);

        unsigned int color = GetColor(34, 40, 53);

        if (selected)
        {
            color = GetColor(48, 83, 125);
        }

        DrawBox(290, y, 570, y + itemHeight, color, TRUE);

        if (selected)
        {
            DrawBox(290, y, 298, y + itemHeight, GetColor(75, 160, 240), TRUE);
        }

        DrawUIString(320, y + 25, categoryNames[i], 
            selected ? GetColor(235, 238, 245) : GetColor(145, 155, 175), 1.4);
    }
}

// --------------------------------
// 右側：設定内容描画
// --------------------------------
void Option::DrawContent()
{
    static const char* categoryNames[] =
    {
        "AUDIO SETTINGS",
        "CONTROL SETTINGS",
        "GRAPHICS SETTINGS",
        "GAMEPLAY SETTINGS"
    };

    DrawUIString(
        680, 275,
        categoryNames[m_SelectedCategory],
        GetColor(235, 238, 245), 1.7);

    switch (static_cast<OptionCategory>(m_SelectedCategory))
    {
    case OptionCategory::Audio:
        DrawAudio();
        break;

    case OptionCategory::Control:
    case OptionCategory::Graphics:
    case OptionCategory::Gameplay:
        DrawUIString(
            700, 420,
            "NOT IMPLEMENTED YET",
            GetColor(145, 155, 175), 1.5);
        break;

    default:
        break;
    }
}

// --------------------------------
// オーディオ設定描画
// --------------------------------
void Option::DrawAudio()
{
    const int rowX = 670;
    const int rowWidth = 610;
    const int rowHeight = 110;

    const int barX = 950;
    const int barWidth = 250;
    const int barHeight = 14;

    const int startY = 350;
    const int interval = 145;

    const char* itemNames[] =
    {
        "BGM VOLUME",
        "SE VOLUME"
    };

    int values[] =
    {
        m_BGMVolume,
        m_SEVolume
    };

    for (int i = 0; i < static_cast<int>(AudioItem::Max); i++)
    {
        int y = startY + i * interval;

        bool selected = m_FocusPanel == FocusPanel::Content && m_SelectedAudioItem == i;

        unsigned int rowColor = GetColor(34, 40, 53);

        if (selected)
        {
            rowColor = GetColor(48, 83, 125);
        }

        // 項目背景
        DrawBox(
            rowX, y,
            rowX + rowWidth, y + rowHeight,
            rowColor, TRUE);

        // 項目名
        DrawUIString(
            rowX + 25, y + 22,
            itemNames[i],
            GetColor(235, 238, 245), 1.4);

        // 音量数値
        DrawFormatString(
            barX, y + 20,
            GetColor(235, 238, 245),
            "%d%%",
            values[i]);

        // 音量バー背景
        DrawBox(barX, y + 58, barX + barWidth, y + 58 + barHeight, GetColor(55, 62, 76), TRUE);

        // 音量バー本体
        int fillWidth = barWidth * values[i] / 100;

        if (fillWidth > 0)
        {
            DrawBox(barX, y + 58, barX + fillWidth, y + 58 + barHeight, GetColor(75, 160, 240), TRUE);
        }

        if (selected)
        {
            DrawUIString( rowX + 25, y + 75, "LEFT / RIGHT TO CHANGE", GetColor(235, 238, 245), 1.0);
        }
    }
}