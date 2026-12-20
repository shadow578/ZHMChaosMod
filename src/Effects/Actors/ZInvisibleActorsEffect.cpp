#include "ZInvisibleActorsEffect.h"

#include "Registry.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/EntityUtils.h"

using Utils::EActorStateFlags;

void ZInvisibleActorsEffect::Start()
{
    ZMinimapNoActorsEffect::Start();
    SetAllActorsVisibility(false);
}

void ZInvisibleActorsEffect::Stop()
{
    ZMinimapNoActorsEffect::Stop();
    SetAllActorsVisibility(true);
}

void ZInvisibleActorsEffect::SetAllActorsVisibility(const bool p_bVisible)
{
    for (auto& s_rActor : Utils::GetActors(EActorStateFlags::Enabled))
    {
        if (!s_rActor)
        {
            continue;
        }

        Utils::SetProperty<bool>(s_rActor.m_entityRef, "m_bVisible", p_bVisible);
    }
}

REGISTER_CHAOS_EFFECT(ZInvisibleActorsEffect)
