#include "SimpleAIGoalEffects.h"

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"

using Utils::EActorStateFlags;

void ZSimpleAIGoalEffect::Start()
{
    const auto s_rPlayer = Utils::GetLocalPlayer();
    if (!s_rPlayer)
    {
        return;
    }

    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans, s_rPlayer))
    {
        return;
    }

    m_aAffectedActors.clear();

    for (auto& [s_rActor, s_fDistance] : Utils::GetNearbyActors(
             s_mPlayerTrans.Pos,
             100,
             m_fRadius,
             EActorStateFlags::Enabled | EActorStateFlags::Alive // goal only works for actors that are alive
         ))
    {
        if (auto s_Binding = GetAIGoalBinding(s_rActor))
        {
            // ensure goal is targeted at the player
            s_Binding.m_rTarget = s_rPlayer.m_entityRef;

            // set and activate goal
            s_Binding.m_goal = m_eGoal;
            s_Binding.Renew();

            m_aAffectedActors.push_back(s_rActor);
        }
    }
}

void ZSimpleAIGoalEffect::Stop()
{
    for (auto& s_rActor : m_aAffectedActors)
    {
        if (auto s_Binding = GetAIGoalBinding(s_rActor))
        {
            s_Binding.Expire();
        }
    }
}

bool ZSimpleAIGoalEffect::IsCompatibleWith(const IChaosEffect* p_pOther) const
{
    return IChaosEffect::IsCompatibleWith(p_pOther)
           && !Utils::IsInstanceOf<ZSimpleAIGoalEffect>(p_pOther); // SimpleAIGoalEffects are not compatible, as they use the same underlying entity binding.
}

REGISTER_CHAOS_EFFECT_PARAM(
    investigatedisguise,
    ZSimpleAIGoalEffect,
    "investigatedisguise",
    "Ruin Disguise",
    EAIGoal::AIG_InvestigateDisguise
);

REGISTER_CHAOS_EFFECT_PARAM(
    kill,
    ZSimpleAIGoalEffect,
    "kill",
    "Actors Panic",
    EAIGoal::AIG_Kill // Guards will *try* to kill someone, but don't actually target the player (they're missing the knowledge for that). So they just kinda panic.
);
