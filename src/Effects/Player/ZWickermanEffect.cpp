#include "ZWickermanEffect.h"

#include <imgui.h>

#include "Registry.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ZResourceProvider.h"
#include "Helpers/ImGuiExtras.h"

using Utils::EActorStateFlags;

void ZWickermanEffect::LoadResources()
{
    m_pDeathAnimBurnResource = ZResourceProvider::Create<"[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_burn.entitytemplate].pc_entitytemplate">();
}

void ZWickermanEffect::OnClearScene()
{
    m_pDeathAnimBurnResource = nullptr;
}

bool ZWickermanEffect::Available() const
{
    return ZActorUtilsEffectBase::Available()
           && m_pDeathAnimBurnResource && m_pDeathAnimBurnResource->IsAvailable();
}

void ZWickermanEffect::OnDrawDebugUI()
{
    ImGui::TextUnformatted(fmt::format("DeathAnim: {}", m_pDeathAnimBurnResource->ToString()).c_str());

    ImGuiEx::DragFloat("Radius", &m_fRadius, 1.f, 250.f);
}

void ZWickermanEffect::OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining)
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

    for (auto& [s_rActor, s_fDistance] : Utils::GetNearbyActors(
             s_mPlayerTrans.Pos,
             100,
             m_fRadius,
             EActorStateFlags::Enabled,
             EActorStateFlags::Dead // include pacified, they can still burn
         ))
    {
        if (m_sAffectedActors.contains(s_rActor))
        {
            continue;
        }
        m_sAffectedActors.insert(s_rActor);

        if (auto s_Binding = GetActorPickerEffectDramaBinding(s_rActor))
        {
            s_Binding.m_pDramaTemplate = m_pDeathAnimBurnResource->GetResourceID();
            s_Binding.Start(s_rActor);
        }
    }
}

REGISTER_CHAOS_EFFECT(ZWickermanEffect);
