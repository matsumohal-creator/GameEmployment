#include "PlayerTransform.h"
#include "Player.h"
#include "../Enemy/EnemyBase.h"
#include "../Enemy/EnemyManager.h"
#include "../Bullet/BulletManager.h"
#include "../MyMath/MyMath.h"
#include "DxLib.h"
#include "../HitStop/HitStopManager.h"
#include "../Attack/AttackDataManager.h"
#include "../Effect/EffekseerManager.h"
#include "../Sound/SoundManager.h"

PlayerTransform::PlayerTransform(Player* player)
{
    m_Player = player;

    m_IsTransform = false;
    m_TransformEnemy = nullptr;
}

// 変身する関数
void PlayerTransform::Transform(EnemyBase* enemy)
{
    // 既に変身中、または変身演出中なら実行しない
    if (m_IsTransform || m_IsTransforming)
        return;

    if (!enemy)
        return;

    // 変身専用モデルを取得
    EnemyType type = static_cast<EnemyType>(enemy->GetEnemyType());

    int transformModel = EnemyManager::GetInstance()->GetTransformModelHandle(type);

    // 有効なモデルが取得できなければ変身しない
    if (transformModel == -1)
        return;

    // 変身対象を保存
    m_TransformEnemy = enemy;

    // 変身演出開始
    m_IsTransforming = true;
    m_IsReleasing = false;
    m_TransformFrame = 0;

    // 変身前の姿を煙で包む
    EffekseerManager* effekseerManager = EffekseerManager::GetInstance();

    if (effekseerManager)
    {
        effekseerManager->PlayEffect(
            EffekseerEffectType::TransformSmoke,
            m_Player->m_Pos,
            &m_Player->m_Pos
        );
    }

    // 変身SE再生
    SoundManager* soundManager = SoundManager::GetInstance();

    if (soundManager)
    {
        soundManager->PlaySE(SEType::PlayerTransform);
    }

	// 変身中はガードできないようにする
    m_Player->m_GuardState = GuardState::None;
    m_Player->m_IsGuard = false;

    // 攻撃中なら解除
    m_AttackController.CancelAttack();
}

// 変身を解除する関数
void PlayerTransform::ReleaseTransform()
{
    // 変身していない、または演出中なら実行しない
    if (!m_IsTransform || m_IsTransforming)
        return;

    // 変身解除演出開始
    m_IsTransforming = true;
    m_IsReleasing = true;
    m_TransformFrame = 0;

    // 変身解除時にも煙を発生させる
    EffekseerManager* effekseerManager = EffekseerManager::GetInstance();

    if (effekseerManager)
    {
        effekseerManager->PlayEffect(
            EffekseerEffectType::TransformSmoke,
            m_Player->m_Pos,
            &m_Player->m_Pos
        );
    }

    // 変身解除SE再生
    SoundManager* soundManager = SoundManager::GetInstance();

    if (soundManager)
    {
        soundManager->PlaySE(SEType::PlayerTransform);
    }

    // ガード解除
    m_Player->m_GuardState = GuardState::None;
    m_Player->m_IsGuard = false;

    // 攻撃解除
    m_AttackController.CancelAttack();
}

void PlayerTransform::UpdateTransform()
{
    if (!m_IsTransforming)
        return;

    m_TransformFrame++;

    if (m_TransformFrame >= TRANSFORM_DELAY)
    {
        if (m_IsReleasing)
        {
            ApplyReleaseTransform();
        }
        else
        {
            ApplyTransform();
        }
    }
}

// 実際に変身する関数
void PlayerTransform::ApplyTransform()
{
    if (!m_TransformEnemy)
    {
        m_IsTransforming = false;
        m_TransformFrame = 0;
        return;
    }

    EnemyBase* enemy = m_TransformEnemy;

    // 変身専用モデルを取得
    EnemyType type =
        static_cast<EnemyType>(enemy->GetEnemyType());

    int transformModel =
        EnemyManager::GetInstance()->GetTransformModelHandle(type);

    if (transformModel == -1)
    {
        m_IsTransforming = false;
        m_TransformFrame = 0;
        m_TransformEnemy = nullptr;
        return;
    }

    // 変身状態にする
    m_IsTransform = true;
    m_IsTransforming = false;
    m_TransformFrame = 0;

    // 変身前のHP割合を維持して変身後のHPを設定
    float rate =
        (float)m_Player->m_HP /
        m_Player->m_MaxHP;

    m_Player->m_MaxHP =
        enemy->GetTransformHP();

    m_Player->m_HP =
        (int)(m_Player->m_MaxHP * rate);

    // 変身開始時にゲージを全消費
    int consumedGauge =
        m_Player->ConsumeHealGauge();

    // 消費したゲージ量に応じてHPを回復
    int healAmount =
        consumedGauge * TRANSFORM_HEAL_RATE / 100;

    m_Player->Heal(healAmount);

    m_Player->m_Attack =
        enemy->GetTransformAttack();

    // モデルを変身専用モデルに切り替える
    m_Player->m_Handle = transformModel;

    // 敵固有のアニメセットへ切り替え
    m_Player->SetAnimationSet(
        enemy->GetAnimationSet()
    );

    // アニメーション管理対象モデルを変更
    m_Player->m_Animation->Init(
        m_Player->m_Handle
    );

    // 待機アニメーション再生
    m_Player->m_Animation->Play(
        m_Player->GetCurrentAnimationSet()->Get(AnimID::Idle),
        true
    );
}

// 実際に変身を解除する関数
void PlayerTransform::ApplyReleaseTransform()
{
    // HP割合を維持して元に戻す
    float rate =
        (float)m_Player->m_HP /
        m_Player->m_MaxHP;

    m_Player->m_MaxHP = 100;

    m_Player->m_HP =
        (int)(m_Player->m_MaxHP * rate);

    m_Player->m_Attack =
        m_Player->m_DefaultAttack;

    // 変身状態を解除
    m_IsTransform = false;
    m_TransformEnemy = nullptr;

    // 変身演出終了
    m_IsTransforming = false;
    m_IsReleasing = false;
    m_TransformFrame = 0;

    // 攻撃解除
    m_AttackController.CancelAttack();

    // Knightモデルに戻す
    m_Player->m_Handle =
        m_Player->m_PlayerModelHandle;

    // デフォルトのアニメセットに戻す
    m_Player->ResetDefaultAnimationSet();

    // アニメーション管理対象モデルを変更
    m_Player->m_Animation->Init(
        m_Player->m_Handle
    );

    // 待機アニメーション再生
    m_Player->m_Animation->Play(
        m_Player->GetCurrentAnimationSet()->Get(AnimID::Idle),
        true
    );
}

// 軽攻撃を開始する関数
void PlayerTransform::StartLightAttack()
{
    if (m_IsTransforming)
        return;

    if (m_AttackController.IsAttack())
        return;

    // 使用する攻撃タイプを決定
    AttackType attackType = ATTACK_NONE;

    if (m_IsTransform)
    {
        if (!m_TransformEnemy)
        {
            return;
        }

        switch (m_TransformEnemy->GetEnemyType())
        {
        case RED_ENEMY:
            attackType = ATTACK_RED_GROUND;
            break;

        case BLUE_ENEMY:
            attackType = ATTACK_BLUE_FIREBALL;
            break;

        case HANNIBAL:
            attackType = ATTACK_HANNIBAL_DOUBLE;
            break;

        default:
            return;
        }
    }
    else
    {
        // 騎士：通常軽攻撃
        attackType = ATTACK_LIGHT;
    }

    // AttackDataManagerから攻撃データを取得
    AttackDataManager* attackDataManager =
        AttackDataManager::GetInstance();

    if (!attackDataManager)
    {
        printfDx("AttackDataManagerが存在しません。\n");
        return;
    }

    const AttackData* data =
        attackDataManager->GetAttackData(attackType);

    if (!data)
    {
        printfDx(
            "攻撃データが見つかりません。AttackType: %d\n",
            (int)attackType
        );
        return;
    }

    // 攻撃開始
    m_AttackController.StartAttack(*data);

    // 軽攻撃アニメーション
    m_Player->m_Animation->Play(
        m_Player->GetCurrentAnimationSet()->Get(
            AnimID::LightAttack
        ),
        false
    );
}

// 重攻撃を開始する関数
void PlayerTransform::StartHeavyAttack()
{
    if (m_IsTransforming)
        return;

    if (m_AttackController.IsAttack())
        return;

    // 使用する攻撃タイプを決定
    AttackType attackType = ATTACK_NONE;

    if (m_IsTransform)
    {
        if (!m_TransformEnemy)
        {
            return;
        }

        switch (m_TransformEnemy->GetEnemyType())
        {
        case RED_ENEMY:
            attackType = ATTACK_RED_SPIN;
            break;

        case BLUE_ENEMY:
            attackType = ATTACK_BLUE_BREATH;
            break;

        case HANNIBAL:
            attackType = ATTACK_HANNIBAL_SLAM;
            break;

        default:
            return;
        }
    }
    else
    {
        // 騎士：通常重攻撃
        attackType = ATTACK_HEAVY;
    }

    // AttackDataManagerから攻撃データを取得
    AttackDataManager* attackDataManager =
        AttackDataManager::GetInstance();

    if (!attackDataManager)
    {
        printfDx("AttackDataManagerが存在しません。\n");
        return;
    }

    const AttackData* data =
        attackDataManager->GetAttackData(attackType);

    if (!data)
    {
        printfDx(
            "攻撃データが見つかりません。AttackType: %d\n",
            (int)attackType
        );
        return;
    }

    // 攻撃開始
    m_AttackController.StartAttack(*data);

    // 重攻撃アニメーション
    m_Player->m_Animation->Play(
        m_Player->GetCurrentAnimationSet()->Get(
            AnimID::HeavyAttack
        ),
        false
    );
}
// 攻撃の更新処理
void PlayerTransform::UpdateAttack()
{
    if (m_IsTransforming)
    {
        m_AttackController.CancelAttack();
        return;
    }

    if (!m_AttackController.IsAttack())
        return;

    // 現在再生しているアニメーションの時間を取得
    float animationTime =
        m_Player->m_Animation->GetAnimTime();

    // 攻撃状態を更新
    m_AttackController.Update();

    const AttackData& data =
        m_AttackController.GetAttackData();

    // 各ヒットフレームを確認
    for (size_t i = 0; i < data.hitFrames.size(); ++i)
    {
        if (m_AttackController.IsHitFrame(i))
        {
            CheckAttackHit();

            m_AttackController.SetHit(i);
        }
    }

    // アニメーション終了時に攻撃状態も終了
    if (m_AttackController.IsEnd())
    {
        m_AttackController.CancelAttack();
    }
}

// 攻撃判定をチェックする関数
void PlayerTransform::CheckAttackHit()
{
    switch (m_AttackController.GetAttackData().type)
    {
        // 近接攻撃
    case ATTACK_LIGHT:
    case ATTACK_HEAVY:
    case ATTACK_RED_GROUND:
    case ATTACK_RED_SPIN:
    case ATTACK_HANNIBAL_DOUBLE:
    case ATTACK_HANNIBAL_SLAM:
        CheckMeleeAttackHit();
        break;

        // 飛び道具攻撃
    case ATTACK_BLUE_FIREBALL:
        CheckBlueFireBallAttackHit();
        break;

    case ATTACK_BLUE_BREATH:
        CheckBlueBreathAttackHit();
        break;
    }
}

// 近接攻撃の判定を行う共通関数
void PlayerTransform::CheckMeleeAttackHit()
{
    const AttackData& data =
        m_AttackController.GetAttackData();

    int damage =
        (int)(m_Player->m_Attack * data.damageMultiplier);

    AttackEnemy(
        data.range,
        data.dotLimit,
        damage
    );
}

// 青敵：ファイアボール攻撃
// この攻撃は、前方にファイアボールを発射する
void PlayerTransform::CheckBlueFireBallAttackHit()
{
    VECTOR front =
        MyMath::VecForwardZX(
            m_Player->m_Rot.y);

    BulletBase* bullet =
        BulletManager::GetInstance()->CreateBullet(
            m_AttackController.GetAttackData().bulletType);

    bullet->SetTransform(
        VGet(
            m_Player->m_Pos.x,
            m_Player->m_Pos.y + 1.0f,
            m_Player->m_Pos.z),
        VGet(0, 0, 0),
        VGet(1, 1, 1)
    );

    bullet->SetMove(
        VScale(front, 0.3f)
    );

    bullet->SetOwner(OWNER_PLAYER);
}

// 青敵：ブレス攻撃
// この攻撃は、前方にブレスを発射する
void PlayerTransform::CheckBlueBreathAttackHit()
{
    BulletBase* bullet =
        BulletManager::GetInstance()->CreateBullet(
            m_AttackController.GetAttackData().bulletType,
            VGet(
                m_Player->m_Pos.x,
                m_Player->m_Pos.y + 1.2f,
                m_Player->m_Pos.z
            ),
            VGet(0.0f, m_Player->m_Rot.y, 0.0f),
            VGet(1.0f, 1.0f, 1.0f)
        );

    bullet->SetOwner(OWNER_PLAYER);
}

// 攻撃判定を行う関数
void PlayerTransform::AttackEnemy(
    float range,
    float dotLimit,
    int damage)
{
    VECTOR front = MyMath::VecForwardZX(m_Player->m_Rot.y);

	// 射程の二乗を計算
    float rangeSq = range * range;

    // この攻撃で1体以上に命中したか
    bool hitAny = false;

    for (auto enemy : EnemyManager::GetInstance()->GetEnemyList())
    {
        if (!enemy || enemy->IsDead()) continue;

        VECTOR toEnemy = VSub(enemy->GetPos(), m_Player->m_Pos);

        float distSq =
            toEnemy.x * toEnemy.x +
            toEnemy.y * toEnemy.y +
            toEnemy.z * toEnemy.z;

        if (distSq > rangeSq)
        {
            continue;
        }

        if (dotLimit > -1.0f)
        {
            VECTOR dir = VNorm(toEnemy);

            float dot =
                VDot(front, dir);

            if (dot < dotLimit)
            {
                continue;
            }
        }

        // ダメージを与える前の生存状態を記録
        bool wasAlive = !enemy->IsDead();

        // ダメージを与え、実際に減ったHPを取得
        int actualDamage = enemy->TakeDamage(damage);

        // 実際にダメージを与えた場合のみ処理
        if (actualDamage > 0)
        {
            // ヒットエフェクトを再生
            EffekseerManager* effekseerManager =
                EffekseerManager::GetInstance();

            if (effekseerManager)
            {
                EffekseerEffectType effectType =
                    EffekseerEffectType::HitLight;

                switch (m_AttackController.GetAttackType())
                {
                case ATTACK_HEAVY:
                case ATTACK_RED_SPIN:
                case ATTACK_HANNIBAL_SLAM:
                    effectType = EffekseerEffectType::HitHeavy;
                    break;
                }

                // 敵の中心位置を取得
                VECTOR effectPos = enemy->GetCenterPos();

                // プレイヤーから敵へ向かう方向
                VECTOR direction = VNorm(
                    VSub(
                        effectPos,
                        m_Player->m_Pos
                    )
                );

                // 敵の種類に応じて移動距離を決定
                float effectOffset = 0.5f;

                switch (enemy->GetEnemyType())
                {
                case RED_ENEMY:
                case BLUE_ENEMY:
                    effectOffset = 0.5f;
                    break;

                case HANNIBAL:
				case TUTORIAL_ENEMY:
                    effectOffset = 1.2f;
                    break;

                default:
                    effectOffset = 0.5f;
                    break;
                }

                // 敵の中心からプレイヤー側へ移動
                effectPos = VSub(
                    effectPos,
                    VScale(direction, effectOffset)
                );

                // エフェクト再生
                effekseerManager->PlayEffect(
                    effectType,
                    effectPos
                );
            }

            // 非変身中に攻撃が成功した場合
            if (!m_IsTransform)
            {
                // 攻撃成功でゲージ増加
                m_Player->AddHealGauge(
                    HEAL_GAUGE_HIT_GAIN
                );

                // 敵を撃破した場合は追加でゲージ増加
                if (wasAlive && enemy->IsDead())
                {
                    m_Player->AddHealGauge(
                        HEAL_GAUGE_KILL_GAIN
                    );
                }
            }

            // マーキング対象に命中した場合だけ回復
            if (enemy == m_Player->m_MarkedEnemy)
            {
                // 与えた実ダメージの10％を回復
                int healAmount = actualDamage / 10;
                m_Player->Heal(healAmount);

                // マーキング対象を倒した場合は追加回復
                if (wasAlive && enemy->IsDead())
                {
                    m_Player->Heal(20);
                }
            }

            hitAny = true;
        }
    }

    // 複数の敵に命中しても、停止時間は一度だけ設定
    if (hitAny)
    {
        int hitStopFrames = 8;

        AttackType type =
            m_AttackController.GetAttackType();

        switch (type)
        {
        case ATTACK_HEAVY:
        case ATTACK_RED_SPIN:
            hitStopFrames = 12;
            break;

        case ATTACK_HANNIBAL_SLAM:
            hitStopFrames = 16;
            break;

        default:
            hitStopFrames = 8;
            break;
        }

        HitStopManager::Start(hitStopFrames);
    }
}

const char* PlayerTransform::GetLightAttackName() const
{
    if (!m_IsTransform)
    {
        return "通常攻撃";
    }

    if (!m_TransformEnemy)
    {
        return "弱攻撃";
    }

    switch (m_TransformEnemy->GetEnemyType())
    {
    case RED_ENEMY:
        return "地面攻撃";

    case BLUE_ENEMY:
        return "ファイアボール";

    case HANNIBAL:
        return "二連撃";

    default:
        return "弱攻撃";
    }
}

const char* PlayerTransform::GetHeavyAttackName() const
{
    if (!m_IsTransform)
    {
        return "強攻撃";
    }

    if (!m_TransformEnemy)
    {
        return "強攻撃";
    }

    switch (m_TransformEnemy->GetEnemyType())
    {
    case RED_ENEMY:
        return "回転攻撃";

    case BLUE_ENEMY:
        return "ブレス";

    case HANNIBAL:
        return "叩きつけ";

    default:
        return "強攻撃";
    }
}