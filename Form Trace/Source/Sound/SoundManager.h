#pragma once
#include "SoundParam.h"
#include <vector>

class SoundManager
{
public:
    SoundManager();
    ~SoundManager();

    // シングルトン
    static void CreateInstance();
    static SoundManager* GetInstance();
    static void DeleteInstance();

    // 初期化・更新・終了
    bool Load();
    void Update();
    void Fin();

    // 再生
    void PlaySE(SEType type);
    void PlayBGM(BGMType type);
    void StopBGM();

    // 音量設定
    void SetSEVolume(int volume);
    void SetBGMVolume(int volume);

    int GetSEVolume() const;
    int GetBGMVolume() const;

private:
    static SoundManager* m_Instance;

    // サウンドハンドル
    std::vector<int> m_SEHandles;
    std::vector<int> m_BGMHandles;

    // 現在のBGM
    BGMType m_CurrentBGM;

    // 音量（0～255）
    int m_SEVolume;
    int m_BGMVolume;

    bool m_Loaded;
};
