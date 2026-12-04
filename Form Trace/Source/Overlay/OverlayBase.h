#pragma once

class OverlayBase
{
public:
    virtual ~OverlayBase() = default;

    virtual void Init() = 0;
    virtual void Step() = 0;
    virtual void Update() = 0;
    virtual void Draw() = 0;
    virtual void Fin() = 0;
};
