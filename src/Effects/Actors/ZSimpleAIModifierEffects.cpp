#include "ZSimpleAIModifierEffects.h"

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/ActorUtils.h"

#include "Effects/Base/Companion/ZActorFollowPlayerHelperEffectBase.h" // for IsCompatibleWith

using Utils::EActorStateFlags;

void ZSimpleAIModifierEffect::Start()
{
    for (auto& s_rActor : Utils::GetActors(
             EActorStateFlags::Enabled,
             EActorStateFlags::Dead | EActorStateFlags::Pacified
         ))
    {
        if (auto s_ProxyBinding = GetAIModifierBinding(s_rActor))
        {
            s_ProxyBinding.ResetSettings();
            m_FlagSetter(s_ProxyBinding);

            s_ProxyBinding.Set();
        }
    }
}

void ZSimpleAIModifierEffect::Stop()
{
    for (auto& s_rActor : Utils::GetActors(
             EActorStateFlags::Enabled,
             EActorStateFlags::Dead | EActorStateFlags::Pacified
         ))
    {
        if (auto s_ProxyBinding = GetAIModifierBinding(s_rActor))
        {
            s_ProxyBinding.Clear();
        }
    }
}

bool ZSimpleAIModifierEffect::IsCompatibleWith(const IChaosEffect* p_pOther) const
{
    return IChaosEffect::IsCompatibleWith(p_pOther)
           && !Utils::IsInstanceOf<ZSimpleAIModifierEffect>(p_pOther)             // SimpleAIModifierEffects are not compatible, as they use the same underlying entity binding.
           && !Utils::IsInstanceOf<ZActorFollowPlayerHelperEffectBase>(p_pOther); // ActorFollowPlayerHelperEffects provides a AIModifier itself, which could cause conflicts.
}

REGISTER_CHAOS_EFFECT_PARAM(
    onehitpoint,
    ZSimpleAIModifierEffect,
    "onehitpoint",
    "One Hit KO", // TODO idk if this fits
    [](SZAIModifierActorBinding& p_Binding) { p_Binding.m_bOneHitpoint = true; }
);

REGISTER_CHAOS_EFFECT_PARAM(
    blockdeath,
    ZSimpleAIModifierEffect,
    "blockdeath",
    "Actors are Invincible",
    [](SZAIModifierActorBinding& p_Binding) { p_Binding.m_bBlockDeath = true; }
);

REGISTER_CHAOS_EFFECT_PARAM(
    blockmeeleandthrow,
    ZSimpleAIModifierEffect,
    "blockmeeleandthrow",
    "No Melee",
    [](SZAIModifierActorBinding& p_Binding) { p_Binding.m_bBlockMelee = true; p_Binding.m_bBlockDeadlyThrow = true; }
);

REGISTER_CHAOS_EFFECT_PARAM(
    wantsprivacy,
    ZSimpleAIModifierEffect,
    "wantsprivacy",
    "Some Privacy, Please.",
    [](SZAIModifierActorBinding& p_Binding) { p_Binding.m_bWantsPrivacy = true; }
);