#include "ZPacifyForcefieldEffect.h"

#include "Registry.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ImGuiExtras.h"

void ZPacifyForcefieldEffect::OnDrawDebugUI()
{
    ImGuiEx::DragFloat("Radius", &m_fRadius, 0.1f, 100.f);
    ImGuiEx::DragFloat("Impulse Strength", &m_fImpulseStrength, 0.1f, 5000.f);
}

void ZPacifyForcefieldEffect::Start()
{
    m_aTargets.clear();

    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans))
    {
        return;
    }

    for (const auto& [s_rActor, s_fDistance]: Utils::GetNearbyActors(s_mPlayerTrans.Pos, 20, m_fRadius))
    {
        if (auto s_ProxyBinding = GetActorProxyBinding(s_rActor))
        {
            s_ProxyBinding.PacifyActor();
            m_aTargets.push_back(s_rActor);
        }
    }
}

void ZPacifyForcefieldEffect::OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining)
{
    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans))
    {
        return;
    }

    for (const auto& s_rActor : m_aTargets)
    {
        const auto s_rActorSpatial = TEntityRef<ZSpatialEntity>(s_rActor.m_entityRef);
        if (!s_rActorSpatial)
        {
            continue;
        }

        const auto s_mActorTrans = s_rActorSpatial.m_pInterfaceRef->GetObjectToWorldMatrix();
        
        // un-pacify actor outside of radius
        const auto s_fDistance = float4::Distance(s_mActorTrans.Pos, s_mPlayerTrans.Pos);
        if (s_fDistance > m_fRadius)
        {
            if (auto s_ProxyBinding = GetActorProxyBinding(s_rActor))
            {
                s_ProxyBinding.ReviveActor();
            }

            continue;
        }

        // apply impulse outwards if actor is in radius
        if (!s_rActor.m_pInterfaceRef->m_pRagdollHandler)
        {
            continue;
        }

        const auto s_vImpulse = (s_mActorTrans.Pos - s_mPlayerTrans.Pos).Normalized() * m_fImpulseStrength;
        Functions::ZRagdollHandler_ApplyImpulseOnRagdoll->Call(
            s_rActor.m_pInterfaceRef->m_pRagdollHandler,
            {},
            s_vImpulse,
            1,
            false
        );
    }
}

REGISTER_CHAOS_EFFECT(ZPacifyForcefieldEffect);
