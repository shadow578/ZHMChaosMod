#include "ZPacifyForcefieldEffect.h"

#include <Logging.h>

#include "Registry.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ImGuiExtras.h"

using Utils::EActorStateFlags;

#define TAG "[ZPacifyForcefieldEffect] "

void ZPacifyForcefieldEffect::OnDrawDebugUI()
{
    ImGuiEx::DragFloat("Radius", &m_fRadius, 0.1f, 100.f);
    ImGuiEx::DragFloat("Impulse Strength (max)", &m_fImpulseStrengthMax, 0.1f, 5000.f);

    if (ImGui::CollapsingHeader(fmt::format("Tracked Actors ({})", m_sPacifiedActors.size()).c_str()))
    {
        for (const auto& s_rActor : m_sPacifiedActors)
        {
            ImGui::Bullet();
            ImGui::SameLine();
            ImGui::TextUnformatted(fmt::format("{}", s_rActor.m_pInterfaceRef->GetActorName()).c_str());
        }
    }
}

void ZPacifyForcefieldEffect::Start()
{
    m_sPacifiedActors.clear();
    m_bActive = true;
}

void ZPacifyForcefieldEffect::Stop()
{
    m_bActive = false;

    // un-pacify all actors we pacified during the effect
    for (auto& s_rActor : Utils::GetActors(
             EActorStateFlags::Enabled,
             EActorStateFlags::Dead
         ))
    {
        if (!ActorIsPacifiedByUs(s_rActor))
        {
            continue;
        }

        if (auto s_ProxyBinding = GetActorProxyBinding(s_rActor))
        {
            s_ProxyBinding.ReviveActor();
        }
    }

    m_sPacifiedActors.clear();
}

void ZPacifyForcefieldEffect::OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining)
{
    if (!m_bActive)
    {
        return;
    }

    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans))
    {
        return;
    }

    // NOTE: not passing radius or max actors to GetNearbyActors here, as we want to un-pacify actors once
    // they leave the radius.
    // we DO need to include pacified actors, as we need to un-pacify them once they leave the radius.
    for (const auto& [s_rActor, s_fDistance] : Utils::GetNearbyActors(
             s_mPlayerTrans.Pos,
             INT_MAX,
             FLT_MAX,
             EActorStateFlags::Enabled,
             EActorStateFlags::Dead
         ))
    {
        // un-pacify actor outside of radius
        if (s_fDistance > m_fRadius)
        {
            ReviveAndUntrackActor(s_rActor);
            continue;
        }

        // in-range, ensure pacified and apply impulse.
        // pacify is performed even when impulse cannot be applied (e.g. due to ragdoll disabled).
        PacifyAndTrackActor(s_rActor);

        if (!s_rActor.m_pInterfaceRef->m_pRagdollHandler)
        {
            continue;
        }

        const auto s_rActorSpatial = TEntityRef<ZSpatialEntity>(s_rActor.m_entityRef);
        if (!s_rActorSpatial)
        {
            continue;
        }
        const auto s_mActorTrans = s_rActorSpatial.m_pInterfaceRef->GetObjectToWorldMatrix();

        // scale impulse strength based on distance, with full strenght right next to the player.
        const auto s_fImpulseStrength = m_fImpulseStrengthMax * (1.f - (s_fDistance / m_fRadius));

        // apply impulse pointing directly away from player center point
        const auto s_vImpulse = (s_mActorTrans.Pos - s_mPlayerTrans.Pos).Normalized() * s_fImpulseStrength;
        Functions::ZRagdollHandler_ApplyImpulseOnRagdoll->Call(
            s_rActor.m_pInterfaceRef->m_pRagdollHandler,
            {},
            s_vImpulse,
            1,
            false
        );
    }
}

void ZPacifyForcefieldEffect::PacifyAndTrackActor(const TEntityRef<ZActor>& p_rActor)
{
    // abort if not enabled or not alive, as pacifying those may crash the game.
    const auto s_eFlags = Utils::GetActorState(p_rActor);
    if (!HasFlag(s_eFlags, EActorStateFlags::Enabled | EActorStateFlags::Alive))
    {
        return;
    }

    // pacify & track only if the actor is not already pacified by us.
    // this ensures a) we don't have duplicates in m_aPacifiedActors, and
    // b) we don't un-pacify actors that were pacified by other means.
    if (HasFlag(s_eFlags, EActorStateFlags::Pacified) || ActorIsPacifiedByUs(p_rActor))
    {
        return;
    }

    if (auto s_ProxyBinding = GetActorProxyBinding(p_rActor))
    {
        s_ProxyBinding.PacifyActor();
        m_sPacifiedActors.insert(p_rActor);
    }
}

void ZPacifyForcefieldEffect::ReviveAndUntrackActor(const TEntityRef<ZActor>& p_rActor)
{
    if (!ActorIsPacifiedByUs(p_rActor))
    {
        return;
    }

    if (auto s_ProxyBinding = GetActorProxyBinding(p_rActor))
    {
        s_ProxyBinding.ReviveActor();
        m_sPacifiedActors.erase(p_rActor);
    }
}

bool ZPacifyForcefieldEffect::ActorIsPacifiedByUs(const TEntityRef<ZActor>& p_rActor) const
{
    // if actor is not pacified, we cannot have pacified them
    if (!HasFlag(Utils::GetActorState(p_rActor), EActorStateFlags::Pacified))
    {
        return false;
    }

    return m_sPacifiedActors.contains(p_rActor);
}

REGISTER_CHAOS_EFFECT(ZPacifyForcefieldEffect);
