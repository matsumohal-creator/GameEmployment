#pragma once

// SE‚ÌŽí—Þ
enum class SEType
{
    PlayerAttack,
    PlayerDodge,
    PlayerDamage,
    PlayerGuard,
    PlayerTransform,
    PlayerTransformRelease,

    EnemyAttack,
    EnemyDamage,
    EnemyDead,
    EnemyRoar,

    HitLight,
    HitHeavy,

    UISelect,
    UICancel,
    UIDecide,

    Max
};

// BGM‚ÌŽí—Þ
enum class BGMType
{
    Title,
    Battle,
    Boss,
    Clear,
    GameOver,

    Max
};
