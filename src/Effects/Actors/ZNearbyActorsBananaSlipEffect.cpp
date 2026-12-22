#include "ZNearbyActorsBananaSlipEffect.h"

#include <imgui.h>

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ZResourceProvider.h"
#include "Helpers/ImGuiExtras.h"

#include "Effects/Player/ZWickermanEffect.h"

using Utils::EActorStateFlags;

void ZNearbyActorsBananaSlipEffect::LoadResources()
{
    m_pBananaSlipAnimResource = ZResourceProvider::Create<"[assembly:/_pro/design/gamecore/deatheffects.template?/pacifyanimstand_bananaslip.entitytemplate].pc_entitytype">();
}

void ZNearbyActorsBananaSlipEffect::OnClearScene()
{
    m_pBananaSlipAnimResource = nullptr;
}

bool ZNearbyActorsBananaSlipEffect::Available() const
{
    return ZActorUtilsEffectBase::Available()
           && m_pBananaSlipAnimResource && m_pBananaSlipAnimResource->IsAvailable();
}

void ZNearbyActorsBananaSlipEffect::OnDrawDebugUI()
{
    ImGui::TextUnformatted(fmt::format("Anim: {}", m_pBananaSlipAnimResource->ToString()).c_str());

    ImGuiEx::DragFloat("Radius", &m_fRadius, 1.f, 250.f);
}

bool ZNearbyActorsBananaSlipEffect::IsCompatibleWith(const IChaosEffect* p_pOtherEffect) const
{
    return ZActorUtilsEffectBase::IsCompatibleWith(p_pOtherEffect)
           && !Utils::IsInstanceOf<ZWickermanEffect>(p_pOtherEffect); // Wickerman also uses ActorPickerEffectDrama, the animations may conflict.
}

void ZNearbyActorsBananaSlipEffect::Start()
{
    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans))
    {
        return;
    }

    for (auto& [s_rActor, s_fDistance] : Utils::GetNearbyActors(
             s_mPlayerTrans.Pos,
             100,
             m_fRadius
         ))
    {
        if (auto s_Binding = GetActorPickerEffectDramaBinding(s_rActor))
        {
            s_Binding.m_pDramaTemplate = m_pBananaSlipAnimResource->GetResourceID();
            s_Binding.Start(s_rActor);
        }
    }
}

REGISTER_CHAOS_EFFECT(ZNearbyActorsBananaSlipEffect);
