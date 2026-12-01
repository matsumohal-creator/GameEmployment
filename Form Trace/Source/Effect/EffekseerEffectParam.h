#pragma once

// Effekseerの最大パーティクル数
constexpr int EFFEKSEER_MAX_PARTICLE = 10000;
constexpr int EFFEKSEER_EFFECT_MAX = 32;

// エフェクトの種類
enum class EffekseerEffectType
{
    HitLight,       // 通常攻撃ヒット
    HitHeavy,       // 重攻撃ヒット
    TransformSmoke, // 変身時の煙
    PlayerDead,     // プレイヤー死亡
    BossDead,       // ボス死亡
    Max
};
