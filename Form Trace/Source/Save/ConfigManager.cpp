#include "ConfigManager.h"
#include <fstream>
#include <string>
#include <cstdlib>

// 静的メンバー定義
ConfigData ConfigManager::m_ConfigData;

const char* ConfigManager::CONFIG_FILE_PATH = "Data/Save/config.ini";

// 値を0～100に制限
namespace
{
    int ClampVolume(int value)
    {
        if (value < 0)
            return 0;

        if (value > 100)
            return 100;

        return value;
    }
}

// 初期化
void ConfigManager::Init()
{
    Reset();

    // 保存データが存在すれば読み込む
    if (!Load())
    {
        // 初回起動時など、読み込みに失敗した場合
        // 初期設定を使用する
        printf("Config file not found. Using default settings.\n");
    }
}

// 設定データ読み込み
bool ConfigManager::Load()
{
    std::ifstream file(CONFIG_FILE_PATH);

    if (!file.is_open())
    {
        return false;
    }

    std::string line;
    std::string section;

    while (std::getline(file, line))
    {
        // 空行を無視
        if (line.empty())
        {
            continue;
        }

        // セクション判定
        if (line.front() == '[' && line.back() == ']')
        {
            section = line.substr(1, line.size() - 2);
            continue;
        }

        // コメント行を無視
        if (line[0] == ';' || line[0] == '#')
        {
            continue;
        }

        // キーと値を分割
        size_t separator = line.find('=');

        if (separator == std::string::npos)
        {
            continue;
        }

        std::string key = line.substr(0, separator);
        std::string value = line.substr(separator + 1);

        int number = std::atoi(value.c_str());

        if (section == "Config")
        {
            if (key == "Version")
            {
                m_ConfigData.version = number;
            }
        }
        else if (section == "Audio")
        {
            if (key == "BGMVolume")
            {
                m_ConfigData.bgmVolume = ClampVolume(number);
            }
            else if (key == "SEVolume")
            {
                m_ConfigData.seVolume = ClampVolume(number);
            }
        }
    }

    file.close();

    return true;
}

// 設定データ保存
bool ConfigManager::Save()
{
    std::ofstream file(CONFIG_FILE_PATH);

    if (!file.is_open())
    {
        return false;
    }

    // 現在の設定値を保存
    file << "[Config]\n";
    file << "Version=" << m_ConfigData.version << "\n\n";

    file << "[Audio]\n";
    file << "BGMVolume=" << ClampVolume(m_ConfigData.bgmVolume) << "\n";
    file << "SEVolume=" << ClampVolume(m_ConfigData.seVolume) << "\n";

    file.close();

    return true;
}

// 設定データ取得
ConfigData& ConfigManager::GetData()
{
    return m_ConfigData;
}

const ConfigData& ConfigManager::GetDataConst()
{
    return m_ConfigData;
}

// 初期設定に戻す
void ConfigManager::Reset()
{
    m_ConfigData = ConfigData();
}
