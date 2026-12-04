#include "OverlayManager.h"
#include "OverlayBase.h"
#include "Option/Option.h"

OverlayManager::OverlayManager() : m_PopRequested(false)
{
}

OverlayManager::~OverlayManager()
{
    Clear();
}

// Overlayを追加
void OverlayManager::Push(OverlayBase* overlay)
{
    if (!overlay)
    {
        return;
    }

    overlay->Init();
    m_OverlayStack.push_back(overlay);
}

// 最上位Overlayを閉じる要求
void OverlayManager::RequestPop()
{
    if (!m_OverlayStack.empty())
    {
        m_PopRequested = true;
    }
}

// 最上位のOverlayを閉じる
void OverlayManager::Pop()
{
    if (m_OverlayStack.empty())
    {
        return;
    }

    OverlayBase* overlay = m_OverlayStack.back();

    overlay->Fin();
    delete overlay;

    m_OverlayStack.pop_back();
}

// すべてのOverlayを閉じる
void OverlayManager::Clear()
{
    m_PopRequested = false;

    while (!m_OverlayStack.empty())
    {
        Pop();
    }

    m_PopRequested = false;
}

void OverlayManager::OpenOption()
{
    Push(new Option(this));
}


// Overlayの入力処理
void OverlayManager::Step()
{
    if (m_OverlayStack.empty())
    {
        return;
    }

    // 最上位のOverlayだけ入力を受け付ける
    m_OverlayStack.back()->Step();

    // OverlayのStepが終了してから閉じる
    if (m_PopRequested)
    {
        m_PopRequested = false;
        Pop();
    }
}

// Overlayの更新
void OverlayManager::Update()
{
    if (m_OverlayStack.empty())
    {
        return;
    }

    m_OverlayStack.back()->Update();
}

// Overlayの描画
void OverlayManager::Draw()
{
    // 下位から順番に描画
    for (OverlayBase* overlay : m_OverlayStack)
    {
        overlay->Draw();
    }
}

// Overlayが開いているか
bool OverlayManager::IsOpen() const
{
    return !m_OverlayStack.empty();
}

// Sceneの操作・更新を停止するか
bool OverlayManager::IsBlockingScene() const
{
    return IsOpen();
}
