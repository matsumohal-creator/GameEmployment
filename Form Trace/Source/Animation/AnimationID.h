#pragma once

enum class AnimID
{
    Idle,
    Walk,
    Run,
    Jump,
    Fall,
    Land,
    Dead,

    GuardStart,
    GuardLoop,
    GuardEnd,

    Step,

    LightAttack,
    HeavyAttack,

    // Hannibalê—pUŒ‚
    HannibalPunch,
    HannibalKick,
    HannibalCross,

    TransformStart,
    TransformLoop,
    TransformEnd
};