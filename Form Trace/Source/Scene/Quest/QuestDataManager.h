#pragma once
#include "QuestData.h"
#include <vector>
#include <string>
#include <fstream>

class QuestDataManager
{
public:
    QuestDataManager();
    ~QuestDataManager();

    // BINファイル読み込み
    bool Load(const char* filePath);

    // データ解放
    void Fin();

    // クエスト一覧取得
    const std::vector<QuestData>& GetQuestList() const;

    // クエスト数取得
    int GetQuestCount() const;

private:
    // 指定型のデータ読み込み
    template<typename T>
    bool ReadValue(std::ifstream& file, T& value);

    // 文字列読み込み
    bool ReadString(std::ifstream& file, std::string& value);

private:
    std::vector<QuestData> m_QuestList;
};
