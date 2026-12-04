#include "SoundManager.h"
#include "DxLib.h"

SoundManager* SoundManager::m_Instance = nullptr;

SoundManager::SoundManager()
{
    m_CurrentBGM = BGMType::Max;

    m_SEVolume = 255;
    m_BGMVolume = 255;

    m_Loaded = false;
}

SoundManager::~SoundManager()
{
    Fin();
}

// シングルトン生成
void SoundManager::CreateInstance()
{
    if (!m_Instance)
    {
        m_Instance = new SoundManager();
    }
}

SoundManager* SoundManager::GetInstance()
{
    return m_Instance;
}

void SoundManager::DeleteInstance()
{
    if (m_Instance)
    {
        delete m_Instance;
        m_Instance = nullptr;
    }
}

// ロード
bool SoundManager::Load()
{
    if (m_Loaded)
        return true;

    m_SEHandles.resize(static_cast<int>(SEType::Max), -1);

    m_BGMHandles.resize(static_cast<int>(BGMType::Max), -1);

    // SEロード
    const char* sePaths[] =
    {
        "Data/Sound/SE/player_attack.ogg",
        "Data/Sound/SE/player_dodge.ogg",
        "Data/Sound/SE/player_damage.ogg",
        "Data/Sound/SE/player_guard.ogg",
        "Data/Sound/SE/player_transform.ogg",
        "Data/Sound/SE/player_transform_release.ogg",

        "Data/Sound/SE/enemy_attack.ogg",
        "Data/Sound/SE/enemy_damage.ogg",
        "Data/Sound/SE/enemy_dead.ogg",
        "Data/Sound/SE/enemy_roar.ogg",

        "Data/Sound/SE/hit_light.ogg",
        "Data/Sound/SE/hit_heavy.ogg",

        "Data/Sound/SE/ui_select.ogg",
        "Data/Sound/SE/ui_cancel.ogg",
        "Data/Sound/SE/ui_decide.ogg"
    };

    for (int i = 0; i < static_cast<int>(SEType::Max); i++)
    {
        m_SEHandles[i] = LoadSoundMem(sePaths[i]);
    }

    // BGMロード
    const char* bgmPaths[] =
    {
        "Data/Sound/BGM/title.mp3",
        "Data/Sound/BGM/battle.mp3",
        "Data/Sound/BGM/boss.ogg",
        "Data/Sound/BGM/clear.ogg",
        "Data/Sound/BGM/gameover.ogg"
    };

    for (int i = 0; i < static_cast<int>(BGMType::Max); i++)
    {
        m_BGMHandles[i] = LoadSoundMem(bgmPaths[i]);
    }

    m_Loaded = true;

    return true;
}

void SoundManager::Update()
{
}

// SE再生
void SoundManager::PlaySE(SEType type)
{
    if (!m_Loaded)
        return;

    int index = static_cast<int>(type);

    if (index < 0 || index >= m_SEHandles.size())
        return;

    int handle = m_SEHandles[index];

    if (handle == -1)
        return;

    ChangeVolumeSoundMem(m_SEVolume, handle);

    PlaySoundMem(handle, DX_PLAYTYPE_BACK);
}

// BGM再生
void SoundManager::PlayBGM(BGMType type)
{
    if (!m_Loaded)
        return;

    int index = static_cast<int>(type);

    if (index < 0 || index >= m_BGMHandles.size())
        return;

    int handle = m_BGMHandles[index];

    if (handle == -1)
        return;

    // 同じBGMが再生中なら何もしない
    if (m_CurrentBGM == type &&
        CheckSoundMem(handle) == 1)
    {
        return;
    }

    StopBGM();

    ChangeVolumeSoundMem(m_BGMVolume, handle);

    PlaySoundMem(handle, DX_PLAYTYPE_LOOP);

    m_CurrentBGM = type;
}

// BGM停止
void SoundManager::StopBGM()
{
    if (m_CurrentBGM == BGMType::Max)
        return;

    int index = static_cast<int>(m_CurrentBGM);

    if (index >= 0 && index < m_BGMHandles.size())
    {
        int handle = m_BGMHandles[index];

        if (handle != -1)
        {
            StopSoundMem(handle);
        }
    }

    m_CurrentBGM = BGMType::Max;
}

// SE音量設定
void SoundManager::SetSEVolume(int volume)
{
    m_SEVolume = volume;
}

// BGM音量設定
void SoundManager::SetBGMVolume(int volume)
{
    m_BGMVolume = volume;

    if (m_CurrentBGM != BGMType::Max)
    {
        int index = static_cast<int>(m_CurrentBGM);
        int handle = m_BGMHandles[index];

        if (handle != -1)
        {
            ChangeVolumeSoundMem(m_BGMVolume, handle);
        }
    }
}

int SoundManager::GetSEVolume() const
{
    return m_SEVolume;
}

int SoundManager::GetBGMVolume() const
{
    return m_BGMVolume;
}

// 解放
void SoundManager::Fin()
{
    if (!m_Loaded)
        return;

    StopBGM();

    for (int handle : m_SEHandles)
    {
        if (handle != -1)
        {
            DeleteSoundMem(handle);
        }
    }

    for (int handle : m_BGMHandles)
    {
        if (handle != -1)
        {
            DeleteSoundMem(handle);
        }
    }

    m_SEHandles.clear();
    m_BGMHandles.clear();

    m_CurrentBGM = BGMType::Max;
    m_Loaded = false;
}
