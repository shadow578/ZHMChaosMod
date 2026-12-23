#include "ZActorWellbeingChangeEffectBase.h"

#include "Helpers/ActorUtils.h"

using Utils::EActorStateFlags;

void ZActorWellbeingChangeEffectBase::Start()
{
    // note: next frame update will populate the initial states
    m_mLastActorStates.clear();
    m_bMonitorChanges = true;
}

void ZActorWellbeingChangeEffectBase::Stop()
{
    m_mLastActorStates.clear();
    m_bMonitorChanges = false;
}

void ZActorWellbeingChangeEffectBase::OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining)
{
    if (!m_bMonitorChanges)
    {
        return;
    }

    for (auto& s_rActor : Utils::GetActors(EActorStateFlags::Enabled))
    {
        const auto s_CurrentState = GetActorState(s_rActor);

        auto s_it = m_mLastActorStates.find(s_rActor.m_pInterfaceRef);
        if (s_it == m_mLastActorStates.end())
        {
            m_mLastActorStates[s_rActor.m_pInterfaceRef] = s_CurrentState;
            continue;
        }

        const auto s_LastState = s_it->second;
        if (s_CurrentState == s_LastState)
        {
            continue;
        }

        m_mLastActorStates[s_rActor.m_pInterfaceRef] = s_CurrentState;

        OnActorWellbeingChanged(s_rActor, s_LastState, s_CurrentState);
    }
}

ZActorWellbeingChangeEffectBase::SActorState ZActorWellbeingChangeEffectBase::GetActorState(TEntityRef<ZActor> p_rActor)
{
    const auto s_State = Utils::GetActorState(p_rActor);

    return {
        .m_bDead = HasFlag(s_State, EActorStateFlags::Dead),
        .m_bPacified = HasFlag(s_State, EActorStateFlags::Pacified),
    };
}
