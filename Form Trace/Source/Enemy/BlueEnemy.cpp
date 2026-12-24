#include "BlueEnemy.h"
#include "../MyMath/MyMath.h"
#include "../Player/PlayerManager.h"
#include "../Player/Player.h"
#include "../Bullet/BulletManager.h"
#include "EnemyManager.h"

const float ATTACK_DIST = 10.0f; // 攻撃を開始する距離
const float FIREBALL_DIST = 10.0f;
const float BREATH_DIST = 4.5f;
const float KEEP_DIST = 3.0f;

BlueEnemy::BlueEnemy()
{

}

BlueEnemy::~BlueEnemy()
{
}

void BlueEnemy::Init()
{
}

void BlueEnemy::Load()
{
	m_Handle = MV1LoadModel("Data/Enemy/BlueEnemy/BlueEnemy.x");
}

void BlueEnemy::Start()
{
    m_MaxHP = 80;
    m_HP = m_MaxHP;
    m_Attack = 10;

	// 変身後のステータス
    m_TransformHP = 80;
    m_TransformAttack = 10;
    
    m_Move = VGet(0.0f, 0.0f, 0.0f);
    m_EnemyType = BLUE_ENEMY;

    // 攻撃状態
    m_Action = BLUE_ACTION_NONE;
    m_StateFrame = 0;
    m_HasAttackHit = false;
    m_FaceRot = 0.0f;

    // 当たり判定
    m_CollisionRadius = 0.8f;
    m_CollisionHeight = 2.0f;

    // クールタイム
    m_ActionCoolTime = 0;
    m_FireBallCoolTime = 0;
    m_BreathCoolTime = 0;

    // アニメーション初期化
    m_Animation = new Animation();
    m_Animation->Init(m_Handle);

    // アニメーション番号設定
    m_AnimSet.Set(AnimID::Idle, 6);
    m_AnimSet.Set(AnimID::Walk, 29);
    m_AnimSet.Set(AnimID::Run, 23);
    m_AnimSet.Set(AnimID::Dead, 0);
    m_AnimSet.Set(AnimID::LightAttack, 21);
    m_AnimSet.Set(AnimID::HeavyAttack, 15);

    m_Animation->Play(m_AnimSet.Get(AnimID::Idle), true);

    // 共通AI初期化
    InitializeCommonAI(
        20.0f,      // 索敵距離
        0.7071f,    // 視野角
        0.3f,       // HP30%以下で逃亡
        12.0f,      // 逃亡先までの最低距離
        0.2f,       // 逃亡速度
        0.5f,       // 逃亡先への到着判定
        300,        // 回復間隔
        1           // 回復量
    );

    // 遠距離型なので、プレイヤーから離れた位置を追跡目標にする
    m_ChaseApproachDistance = 5.5f;
}

void BlueEnemy::Step()
{
    if (IsDead()) return;

    // 水平方向の移動をリセット
    // Y方向の移動量は維持する
    m_Move.x = 0.0f;
    m_Move.z = 0.0f;

    // クールタイム更新
    CountDown(m_ActionCoolTime);
    CountDown(m_FireBallCoolTime);
    CountDown(m_BreathCoolTime);

    Player* player = PlayerManager::GetInstance()->GetPlayer();

    // プレイヤーがいなくても逃亡処理は続ける
    if (!player &&
        m_CommonState != ENEMY_ESCAPE &&
        m_CommonState != ENEMY_ESCAPE_WAIT)
    {
        return;
    }

    VECTOR playerPos = player->GetPos();
    VECTOR diff = VSub(playerPos, m_Pos);

    float distSq =
        diff.x * diff.x +
        diff.z * diff.z;

    float dist = sqrtf(distSq);

    // --------------------------------
    // 攻撃中
    // --------------------------------
    if (IsAttackAction())
    {
        m_StateFrame--;

        if (m_Action == BLUE_ATTACK_FIREBALL)
        {
            if (m_StateFrame == 20 && !m_HasAttackHit)
            {
                m_HasAttackHit = true;
                FireBallAttack();
            }
        }
        else if (m_Action == BLUE_ATTACK_BREATH)
        {
            // 攻撃開始から13フレーム経過
            if (m_StateFrame == 220 && !m_HasAttackHit)
            {
                m_HasAttackHit = true;
                BreathAttack();
            }
        }

        // 攻撃終了
        if (m_StateFrame <= 0)
        {
            m_Action = BLUE_ACTION_NONE;
            m_CommonState = ENEMY_CHASE;
        }

        return;
    }

    // 共通AI更新
    UpdateCommonEscapeTrigger();
    UpdateCommonPlayerDetection();
    UpdateCommonFacing();

    // --------------------------------
    // 共通AIステート
    // --------------------------------
    switch (m_CommonState)
    {
    case ENEMY_IDLE:
        // プレイヤー発見待ち
        break;

    case ENEMY_CHASE:
    {
        // 近すぎる場合は後退
        if (dist < KEEP_DIST)
        {
            if (dist > 0.001f)
            {
                VECTOR dir = VScale(diff, 1.0f / dist);

                m_Move.x = -dir.x * 0.02f;
                m_Move.z = -dir.z * 0.02f;
            }

            break;
        }

        // FireBallの攻撃可能距離より遠い場合は追跡
        if (dist > FIREBALL_DIST)
        {
            UpdateCommonChase(playerPos, 0.04f);

            if (m_Animation && m_Animation->GetCurrentAnim() != m_AnimSet.Get(AnimID::Walk))
            {
                m_Animation->Play(m_AnimSet.Get(AnimID::Walk), true);
            }

            break;
        }

        // 攻撃クールタイム中はその場で待機
        if (m_ActionCoolTime > 0)
        {
            // 待機アニメーション
            if (m_Animation &&
                m_Animation->GetCurrentAnim() != m_AnimSet.Get(AnimID::Idle))
            {
                m_Animation->Play(m_AnimSet.Get(AnimID::Idle), true);
            }

            break;
        }

        // 攻撃可能距離内ならPlayerの方向を向く
        if (dist <= FIREBALL_DIST)
        {
            m_Move.x = 0.0f;
            m_Move.z = 0.0f;

            TurnToPlayer();

            const float attackAngle = DX_PI_F / 6.0f;

            // 正面を向いていなければ攻撃しない
            if (!IsFacingPlayer(attackAngle))
            {
                if (m_Animation &&
                    m_Animation->GetCurrentAnim() != m_AnimSet.Get(AnimID::Idle))
                {
                    m_Animation->Play(m_AnimSet.Get(AnimID::Idle), true);
                }

                break;
            }

            // Breathの攻撃可能距離内
            if (dist <= BREATH_DIST)
            {
                if (m_BreathCoolTime <= 0)
                {
                    StartBreathAttack();
                }
                else if (m_FireBallCoolTime <= 0)
                {
                    StartFireBallAttack();
                }
            }
            // Breathの距離より遠く、FireBallの距離内
            else
            {
                if (m_FireBallCoolTime <= 0)
                {
                    StartFireBallAttack();
                }
            }
        }

        break;
    }

    case ENEMY_STANDOFF:
        // BlueEnemyでは基本的に使用しない
        // 必要になった場合は距離調整行動を追加
        break;

    case ENEMY_ESCAPE:
        UpdateCommonEscape();
        break;

    case ENEMY_ESCAPE_WAIT:
        UpdateCommonEscapeWait();
        break;
    }
}

// プレイヤーの死亡時に敵のステートをリセットする処理を行う関数
void BlueEnemy::ResetForPlayerDeath()
{
    // EnemyBase側の共通処理
    EnemyBase::ResetForPlayerDeath();

    // AI状態を待機へ戻す
    m_CommonState = ENEMY_IDLE;

    m_Action = BLUE_ACTION_NONE;
    m_StateFrame = 0;
    m_HasAttackHit = false;

    // AI用の向きをリセット
    m_FaceRot = 0.0f;

    // BlueEnemy固有のクールタイムをリセット
    m_ActionCoolTime = 0;
    m_FireBallCoolTime = 0;
    m_BreathCoolTime = 0;

    // 待機アニメーション
    if (m_Animation)
    {
        m_Animation->Play(m_AnimSet.Get(AnimID::Idle), true);
    }
}

void BlueEnemy::FireBallAttack()
{
    m_ActionCoolTime = 30;
    m_FireBallCoolTime = 90;

    BulletBase* bullet = BulletManager::GetInstance()->CreateBullet(FIREBALL_BULLET);

    bullet->SetTransform(
        VGet(
            m_Pos.x,
            m_Pos.y + 1.2f,
            m_Pos.z),
        VGet(0, 0, 0),
        VGet(1, 1, 1));

    bullet->SetOwner(OWNER_ENEMY);

    VECTOR forward;

    forward.x = sinf(m_FaceRot);
    forward.y = 0.0f;
    forward.z = cosf(m_FaceRot);

    bullet->SetMove(VScale(forward, 0.15f));
}

void BlueEnemy::BreathAttack()
{
    m_ActionCoolTime = 225;
    m_BreathCoolTime = 150;

    VECTOR forward;

    forward.x = sinf(m_FaceRot);
    forward.y = 0.0f;
    forward.z = cosf(m_FaceRot);

    VECTOR pos = VAdd(
        VGet(m_Pos.x, m_Pos.y + 1.0f, m_Pos.z),
        VScale(forward, 2.0f)
    );

    BulletBase* bullet =
        BulletManager::GetInstance()->CreateBullet(
            BREATH_BULLET,
            pos,
            VGet(0.0f, m_FaceRot, 0.0f),
            VGet(1.0f, 1.0f, 1.0f)
        );

    bullet->SetOwner(OWNER_ENEMY);
}

// 呼ばれたオブジェクトの複製を作る関数
EnemyBase* BlueEnemy::Clone()
{
    BlueEnemy* clone = new BlueEnemy;

    *clone = *this;

    clone->m_Handle =
        MV1DuplicateModel(m_Handle);

    CloneAnimationTo(clone);

    return clone;
}

void BlueEnemy::StartFireBallAttack()
{
    m_Action = BLUE_ATTACK_FIREBALL;
    m_StateFrame = 76;
    m_HasAttackHit = false;

    if (m_Animation)
    {
        m_Animation->Play(m_AnimSet.Get(AnimID::LightAttack), false);
    }
}

void BlueEnemy::StartBreathAttack()
{
    m_Action = BLUE_ATTACK_BREATH;
    m_StateFrame = 240;
    m_HasAttackHit = false;

    if (m_Animation)
    {
        m_Animation->Play(m_AnimSet.Get(AnimID::HeavyAttack), false);
    }
}

bool BlueEnemy::IsAttackAction() const
{
    return
        m_Action == BLUE_ATTACK_FIREBALL ||
        m_Action == BLUE_ATTACK_BREATH;
}

// Playerの方向へ旋回する
void BlueEnemy::TurnToPlayer()
{
    Player* player =
        PlayerManager::GetInstance()->GetPlayer();

    if (!player) return;

    VECTOR diff = VSub(player->GetPos(), m_Pos);

    if (diff.x * diff.x + diff.z * diff.z <= 0.0001f)
    {
        return;
    }

    // EnemyBase側と同じ角度計算
    float targetRot =
        atan2f(diff.x, diff.z) + DX_PI_F;

    float rotDiff = targetRot - m_Rot.y;

    while (rotDiff > DX_PI_F)
    {
        rotDiff -= DX_TWO_PI_F;
    }

    while (rotDiff < -DX_PI_F)
    {
        rotDiff += DX_TWO_PI_F;
    }

    const float turnSpeed = 0.05f;

    if (fabsf(rotDiff) > turnSpeed)
    {
        m_Rot.y +=
            (rotDiff > 0.0f) ? turnSpeed : -turnSpeed;
    }
    else
    {
        m_Rot.y = targetRot;
    }

    // 攻撃方向もモデルの向きに合わせる
    m_FaceRot = m_Rot.y - DX_PI_F;
}

// Playerが正面の指定角度以内にいるか
bool BlueEnemy::IsFacingPlayer(float angle) const
{
    Player* player =
        PlayerManager::GetInstance()->GetPlayer();

    if (!player) return false;

    VECTOR diff = VSub(player->GetPos(), m_Pos);

    diff.y = 0.0f;

    float lengthSq =
        diff.x * diff.x + diff.z * diff.z;

    if (lengthSq <= 0.0001f)
    {
        return true;
    }

    diff = VNorm(diff);

    // EnemyBase側のモデル角度に合わせる
    VECTOR forward = VGet(
        -sinf(m_Rot.y),
        0.0f,
        -cosf(m_Rot.y)
    );

    float dot = VDot(forward, diff);

    return dot >= cosf(angle);
}