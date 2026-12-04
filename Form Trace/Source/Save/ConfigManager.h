#pragma once
#include "ConfigData.h"

class ConfigManager
{
public:
    // 初期化
    static void Init();

    // 設定データの読み込み・保存
    static bool Load();
    static bool Save();

    // 設定データ取得
    static ConfigData& GetData();
    static const ConfigData& GetDataConst();

    // 初期設定に戻す
    static void Reset();

private:
    static ConfigData m_ConfigData;

    // 保存ファイルのパス
    static const char* CONFIG_FILE_PATH;
};
