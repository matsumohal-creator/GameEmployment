#pragma once
#include <vector>

class OverlayBase;

class OverlayManager
{
public:
    OverlayManager();
    ~OverlayManager();

public:
    // Overlayを追加
    void Push(OverlayBase* overlay);

    // 最上位Overlayを閉じる要求
    void RequestPop();

    // 最上位のOverlayを閉じる
    void Pop();

    // すべてのOverlayを閉じる
    void Clear();

    void OpenOption();

    // Overlayの処理
    void Step();
    void Update();
    void Draw();

    // Overlayが開いているか
    bool IsOpen() const;

    // Sceneの操作・更新を停止するか
    bool IsBlockingScene() const;

private:
    std::vector<OverlayBase*> m_OverlayStack;

    // Pop要求が出ているか
    bool m_PopRequested;
};
