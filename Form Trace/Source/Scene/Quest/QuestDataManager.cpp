
#include "QuestDataManager.h"
#include <fstream>
#include <cstdint>
#include <unordered_set>
#include <limits>
#include <cstring>
#include <utility>

namespace
{
    constexpr char QUEST_MAGIC[4] = { 'Q', 'S', 'T', 'D' };

    // BINバージョン
    constexpr int QUEST_VERSION = 2;

    // 読み込み可能な最大クエスト数
    constexpr int MAX_QUEST_COUNT = 1000;

    // 文字列の最大バイト数
    constexpr int MAX_STRING_LENGTH = 1024 * 1024;

    // EnemyTypeの種類数
    constexpr int ENEMY_TYPE_COUNT = 4;

    // EnemyTypeの値とExcel列の順番を合わせる
    constexpr int ENEMY_TYPE_ORDER[ENEMY_TYPE_COUNT] =
    {
        0,  // RED_ENEMY
        1,  // BLUE_ENEMY
        2,  // TUTORIAL_ENEMY
        3   // HANNIBAL
    };
}

QuestDataManager::QuestDataManager()
{
}

QuestDataManager::~QuestDataManager()
{
    Fin();
}

// BINファイル読み込み
bool QuestDataManager::Load(const char* filePath)
{
    Fin();

    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
    {
        return false;
    }

    // =====================================
    // ヘッダー読み込み
    // =====================================

    char magic[4] = {};

    file.read(magic, sizeof(magic));

    if (!file || memcmp(magic, QUEST_MAGIC, sizeof(magic)) != 0)
    {
        return false;
    }

    int32_t version = 0;
    int32_t recordCount = 0;

    if (!ReadValue(file, version)) return false;
    if (!ReadValue(file, recordCount)) return false;

    if (version != QUEST_VERSION)
    {
        return false;
    }

    if (recordCount <= 0 || recordCount > MAX_QUEST_COUNT)
    {
        return false;
    }

    // =====================================
    // 各クエストデータ読み込み
    // =====================================

    std::vector<QuestData> loadedList;
    std::unordered_set<int> usedIDs;

    for (int i = 0; i < recordCount; i++)
    {
        QuestData data{};

        int32_t questID = 0;
        int32_t maxLife = 0;
        int32_t conditionType = 0;
        int32_t targetCount = 0;
        int32_t targetEnemyType = 0;

        // ---------------------------------
        // QuestID
        // ---------------------------------

        if (!ReadValue(file, questID)) return false;

        if (questID < 0 || questID >= QUEST_ID_MAX)
        {
            return false;
        }

        if (usedIDs.find(questID) != usedIDs.end())
        {
            return false;
        }

        usedIDs.insert(questID);

        data.id = static_cast<QuestID>(questID);

        // ---------------------------------
        // 文字列
        // ---------------------------------

        if (!ReadString(file, data.name)) return false;
        if (!ReadString(file, data.description)) return false;
        if (!ReadString(file, data.stagePath)) return false;
        if (!ReadString(file, data.stageName)) return false;
        if (!ReadString(file, data.stageImagePath)) return false;

        // ---------------------------------
        // 最大残機
        // ---------------------------------

        if (!ReadValue(file, maxLife)) return false;

        if (maxLife < 1)
        {
            return false;
        }

        data.maxLife = maxLife;

        // ---------------------------------
        // 達成条件
        // ---------------------------------

        if (!ReadValue(file, conditionType)) return false;
        if (!ReadValue(file, targetCount)) return false;
        if (!ReadValue(file, targetEnemyType)) return false;

        if (conditionType < QUEST_CONDITION_NONE ||
            conditionType > QUEST_CONDITION_DEFEAT_TARGET_TYPE)
        {
            return false;
        }

        if (targetCount < 0 ||
            targetEnemyType < -1 ||
            targetEnemyType >= ENEMY_TYPE_COUNT)
        {
            return false;
        }

        data.condition.type =
            static_cast<QuestConditionType>(conditionType);

        data.condition.targetCount = targetCount;
        data.condition.targetEnemyType = targetEnemyType;

        // ---------------------------------
        // 達成条件の組み合わせチェック
        // ---------------------------------

        switch (data.condition.type)
        {
        case QUEST_CONDITION_NONE:
        case QUEST_CONDITION_DEFEAT_ALL:

            if (targetCount != 0 || targetEnemyType != -1)
            {
                return false;
            }

            break;

        case QUEST_CONDITION_DEFEAT_COUNT:

            if (targetCount < 1 || targetEnemyType != -1)
            {
                return false;
            }

            break;

        case QUEST_CONDITION_DEFEAT_TARGET_TYPE:

            if (targetCount < 1 || targetEnemyType < 0)
            {
                return false;
            }

            break;
        }

        // ---------------------------------
        // 敵出現数
        // ---------------------------------

        data.enemies.clear();

        for (int enemyIndex = 0;
            enemyIndex < ENEMY_TYPE_COUNT;
            enemyIndex++)
        {
            int32_t enemyCount = 0;

            if (!ReadValue(file, enemyCount))
            {
                return false;
            }

            // 負数は不正
            if (enemyCount < 0)
            {
                return false;
            }

            // 出現数が0の敵は登録しない
            if (enemyCount > 0)
            {
                QuestEnemyInfo enemyInfo{};

                enemyInfo.enemyType =
                    ENEMY_TYPE_ORDER[enemyIndex];

                enemyInfo.count = enemyCount;

                data.enemies.push_back(enemyInfo);
            }
        }

        loadedList.push_back(std::move(data));
    }

    // =====================================
    // 読み込み成功
    // =====================================

    m_QuestList = std::move(loadedList);

    return true;
}

// 指定型のデータ読み込み
template<typename T>
bool QuestDataManager::ReadValue(
    std::ifstream& file,
    T& value)
{
    file.read(
        reinterpret_cast<char*>(&value),
        sizeof(T)
    );

    return static_cast<bool>(file);
}

// 文字列読み込み
// 文字列のバイト数: int32
bool QuestDataManager::ReadString(
    std::ifstream& file,
    std::string& value)
{
    int32_t length = 0;

    if (!ReadValue(file, length))
    {
        return false;
    }

    if (length < 0 || length > MAX_STRING_LENGTH)
    {
        return false;
    }

    value.clear();

    if (length == 0)
    {
        return true;
    }

    value.resize(length);

    file.read(&value[0], length);

    return static_cast<bool>(file);
}

void QuestDataManager::Fin()
{
    m_QuestList.clear();
}

// クエスト一覧取得
const std::vector<QuestData>&
QuestDataManager::GetQuestList() const
{
    return m_QuestList;
}

// クエスト数取得
int QuestDataManager::GetQuestCount() const
{
    return static_cast<int>(m_QuestList.size());
}
