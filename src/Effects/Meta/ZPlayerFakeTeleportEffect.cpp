#include "ZPlayerFakeTeleportEffect.h"

#include <imgui.h>

#include "Registry.h"
#include "ZConfigurationAccessor.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ImGuiExtras.h"

#include <typeinfo>

void ZPlayerFakeTeleportEffect::OnDrawDebugUI()
{
    ZWrapperEffectBase::OnDrawDebugUI();

    ImGui::SeparatorText("ZPlayerFakeTeleportEffect");

    ImGui::BeginDisabled();

    ImGui::Checkbox("m_bInFakeTeleport", &m_bInFakeTeleport);
    ImGui::TextUnformatted(fmt::format("m_fElapsedTime: {:.2f}", m_fElapsedTime).c_str());

    ImGui::EndDisabled();
}

bool ZPlayerFakeTeleportEffect::IsCompatibleWith(const IChaosEffect* p_pOther) const
{
    return IChaosEffect::IsCompatibleWith(p_pOther)
           && m_pWrapped->IsCompatibleWith(p_pOther)
           && typeid(*p_pOther) != typeid(*m_pWrapped); // same effect class as wrapped?
}

void ZPlayerFakeTeleportEffect::Start()
{
    if (Utils::GetPlayerTransform(m_mOriginalTrans))
    {
        m_bInFakeTeleport = true;
        m_fElapsedTime = 0.f;
        ZWrapperEffectBase::Start();
    }
}

void ZPlayerFakeTeleportEffect::Stop()
{
    ZWrapperEffectBase::Stop();
}

void ZPlayerFakeTeleportEffect::OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining)
{
    if (!m_bInFakeTeleport)
    {
        return;
    }

    m_fElapsedTime += p_fDeltaTime;
    if (m_fElapsedTime >= m_fWaitTime)
    {
        Utils::TeleportPlayer(m_mOriginalTrans);
        m_bInFakeTeleport = false;
    }
}

std::string ZPlayerFakeTeleportEffect::GetName() const
{
    return IChaosEffect::GetName() + "_" + ZWrapperEffectBase::GetName();
}

std::string ZPlayerFakeTeleportEffect::GetDisplayName(const bool p_bVoting) const
{
    if (!m_bInFakeTeleport && !p_bVoting)
    {
        // we teleported back, so we can reveal the effect name now.
        // since m_bInFakeTeleport is only set once Start() is called, we also
        // check for p_bVoting, which will be true during voting (before Start() gets called).
        return "Fake Teleport";
    }

    // pass-through the wrapped effect's name so player cannot tell it's fake.
    return ZWrapperEffectBase::GetDisplayName(p_bVoting);
}

void ZPlayerFakeTeleportEffect::LoadConfiguration(const ZConfigurationAccessor* p_pConfiguration)
{
    IChaosEffect::LoadConfiguration(p_pConfiguration);

    m_fWaitTime = p_pConfiguration->GetFloat("WaitTime", m_fWaitTime);
}

void ZPlayerFakeTeleportEffect::DrawConfigUI(ZConfigurationAccessor* p_pConfiguration)
{
    IChaosEffect::DrawConfigUI(p_pConfiguration);

    if (ImGuiEx::DragFloat("Wait Time", &m_fWaitTime, 2.f, 30.f))
    {
        p_pConfiguration->SetDouble("WaitTime", m_fWaitTime);
    }
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Time to wait before reverting the teleport.");
    }
}

#include "Effects/Player/ZTeleportEffect.h"
#include "Effects/Player/ZTeleportToSightEffect.h"
#include "Effects/Player/ZReturnToSpawnEffect.h"
#include "Effects/Player/ZSwapPlayerWithActorEffect.h"

#define REGISTER_FAKE_TELEPORT(WRAPPED_EFFECT_CLASS, ...) \
    REGISTER_CHAOS_EFFECT_PARAM(WRAPPED_EFFECT_CLASS, ZPlayerFakeTeleportEffect, std::make_unique<WRAPPED_EFFECT_CLASS>(__VA_ARGS__))

// REGISTER_FAKE_TELEPORT(ZTeleportEffect);
REGISTER_FAKE_TELEPORT(ZTeleportToSightEffect);
REGISTER_FAKE_TELEPORT(ZReturnToSpawnEffect);
REGISTER_FAKE_TELEPORT(ZSwapPlayerWithActorEffect);
