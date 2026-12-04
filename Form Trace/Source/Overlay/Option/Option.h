#pragma once
#include "../OverlayBase.h"

class OverlayManager;

class Option : public OverlayBase
{
public:
    explicit Option(OverlayManager* manager);
    ~Option() override;

public:
    void Init() override;
    void Step() override;
    void Update() override;
    void Draw() override;
    void Fin() override;

private:

	// オプションのカテゴリ
    enum class OptionCategory
    {
        Audio,
        Control,
        Graphics,
        Gameplay,
        Max
    };

	// フォーカスされているパネル
    enum class FocusPanel
    {
        Category,
        Content
    };

	// オーディオ設定項目
    enum class AudioItem
    {
        BGMVolume,
        SEVolume,
        Max
    };

private:
    OverlayManager* m_OverlayManager;

    FocusPanel m_FocusPanel;

	// 選択中のカテゴリー
    int m_SelectedCategory;
    // 音量設定内の選択項目
    int m_SelectedAudioItem;

    // 音量（0～100%）
    int m_BGMVolume;
    int m_SEVolume;

private:
    void ChangeVolume(int amount);
    void ApplyVolume();

    void DrawCategory();
    void DrawContent();
    void DrawAudio();
};
