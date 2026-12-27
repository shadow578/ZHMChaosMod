#include "ZTeleportToSightEffect.h"

#include <Logging.h>
#include <imgui.h>
#include <IconsMaterialDesign.h>

#include <Glacier/ZSpatialEntity.h>

#include "Registry.h"
#include "Helpers/Utils.h"
#include "Helpers/Math.h"
#include "Helpers/PlayerUtils.h"

#include <optional>
#include <initializer_list>
#include <string_view>

#define TAG "[ZTeleportToSightEffect] "

#define DEFINE_TARGET(NAME, X, Y, Z) {NAME, float4(X, Y, Z, 0.f)}
static const SSceneTeleportTargetsInfo g_aMapInfos[] = {
    {"paris", //
     {
         DEFINE_TARGET("Test A", 0.f, 0.f, 0.f),
         DEFINE_TARGET("Test B", 0.f, 0.f, 0.f)
     }},
    {"assembly:/_pro/scenes/missions/miami/scene_flamingo.entity", // Miami
     {
         DEFINE_TARGET("Dolphin Fountain", -213.17f, -99.06f, 3.30f), // Fountain in Front of Knox's Building
         DEFINE_TARGET("Race Podium", -135.35f, 43.84f, 5.42f),       // Podium
         DEFINE_TARGET("Flamingo Dancer", -93.30f, -76.42f, 0.63f),   // Flamingo at Entrance
         DEFINE_TARGET("Knox's Heli", -169.46f, -56.34f, 22.03f),     // Top of Knox's Heli
         DEFINE_TARGET("Flamingo Hotel", -33.24f, 105.49f, 21.72f),   // Flamingo Hotel (Top of Sign)
         DEFINE_TARGET("Scoreboard", -129.41f, 96.90f, 22.04f),       // Top of Race Score Display
         DEFINE_TARGET("Announcer's Booth", -102.23f, 11.85f, 7.60f), // Announcer's Booth
     }}
};
#undef DEFINE_TARGET

void ZTeleportToSightEffect::OnEnterScene(const std::string_view& p_sScene)
{
    m_sCurrentScene = p_sScene;

    // populate m_oCurrentMapSites based on the current scene
    m_oCurrentMapInfo.reset();
    m_oNextTarget.reset();
    for (const auto& s_MapInfo : g_aMapInfos)
    {
        if (s_MapInfo.m_sScene == p_sScene)
        {
            m_oCurrentMapInfo = s_MapInfo;
            break;
        }
    }

    // pre-pick the next site so it can show up in GetDisplayName()
    PickNextTarget();
}

void ZTeleportToSightEffect::OnClearScene()
{
    m_sCurrentScene.clear();
    m_oCurrentMapInfo.reset();
    m_oNextTarget.reset();
}

bool ZTeleportToSightEffect::Available() const
{
    return IChaosEffect::Available()
#if _DEBUG
           && true // always available in debug build, so DebugUI is available for creating new targets.
#endif
           && m_oCurrentMapInfo.has_value()
           && m_oNextTarget.has_value();
}

std::string ZTeleportToSightEffect::GetDisplayName(const bool p_bVoting) const
{
    if (!m_oNextTarget.has_value())
    {
        // may happen in config mode.
        return "Teleport to Sight";
    }

    return fmt::format("Teleport to {}", m_oNextTarget.value().m_sName);
}

void ZTeleportToSightEffect::OnDrawDebugUI()
{
    ImGui::TextUnformatted(fmt::format("Current Scene: '{}'", m_sCurrentScene).c_str());
    ImGui::SameLine();
    if (ImGui::Button(ICON_MD_CONTENT_COPY))
    {
        Utils::CopyToClipboard(m_sCurrentScene);
    }

    if (ImGui::Button(ICON_MD_CONTENT_COPY " Copy Current Location"))
    {
        SMatrix s_mPlayerTrans;
        if (Utils::GetPlayerTransform(s_mPlayerTrans))
        {
            const auto s_vPos = s_mPlayerTrans.Pos;
            const auto s_sStr = fmt::format("DEFINE_TARGET(\"\", {:.2f}f, {:.2f}f, {:.2f}f),", s_vPos.x, s_vPos.y, s_vPos.z);

            Logger::Debug(TAG "{}", s_sStr);
            Utils::CopyToClipboard(s_sStr);
        }
    }

    if (ImGui::CollapsingHeader("Current Map Sites"))
    {
        if (m_oCurrentMapInfo.has_value())
        {
            for (const auto& s_Target : m_oCurrentMapInfo->m_aTargets)
            {
                if (ImGui::Button(fmt::format("Teleport to {}", s_Target.m_sName).c_str()))
                {
                    Utils::TeleportPlayer(s_Target.m_vPosition);
                }
            }
        }
        else
        {
            ImGui::TextUnformatted("No sites available.");
        }
    }
}

void ZTeleportToSightEffect::Start()
{
    // ensure we have a valid target
    if (!m_oNextTarget.has_value())
    {
        Logger::Warn(TAG "m_oNextTarget was nullopt during Start(), attempting re-select.");
        PickNextTarget();

        if (!m_oNextTarget.has_value())
        {
            Logger::Error(TAG "m_oNextTarget was still nullopt after re-selecting, aborting effect.");
            return;
        }
    }

    // do the teleport
    Logger::Debug(TAG "Teleporting player to '{}' @ {}", m_oNextTarget->m_sName, m_oNextTarget->m_vPosition);
    Utils::TeleportPlayer(m_oNextTarget->m_vPosition);
}

void ZTeleportToSightEffect::Stop()
{
    // prepare the next target for next voting / start
    // we need to do this here instead of in Start() as otherwise the display name would change after the effect is voted & started.
    // since we're guranteed to not be up for voting again immediately (incompatible with self), picking the next target here is safe.
    PickNextTarget();
}

void ZTeleportToSightEffect::PickNextTarget()
{
    if (!m_oCurrentMapInfo.has_value())
    {
        Logger::Error(TAG "Cannot pick next site, m_oCurrentMapInfo is nullopt");
        return;
    }

    if (m_oCurrentMapInfo->m_aTargets.empty())
    {
        Logger::Error(TAG "Cannot pick next site, m_oCurrentMapInfo has no targets");
        return;
    }

    // pick random target for current scene, ensuring it's not the same.
    // limit this to 10 attempts to avoid infinite loops in bad-luck scenarios.
    const auto s_oPrevTarget = m_oNextTarget;
    auto s_nAttempts = 0;
    for (; s_nAttempts < 10; s_nAttempts++)
    {
        const auto s_NextTarget = Math::SelectRandomElement(m_oCurrentMapInfo->m_aTargets);
        m_oNextTarget = s_NextTarget;

        // skip further checks if theres only one target available
        if (m_oCurrentMapInfo->m_aTargets.size() <= 1)
        {
            break;
        }

        // if we previously had a target, ensure we don't pick the same one again
        if (s_oPrevTarget.has_value() && s_NextTarget.m_sName == s_oPrevTarget->m_sName)
        {
            // picked the same target, retry
            continue;
        }

        // different, we're good
        break;
    }

    if (!m_oNextTarget.has_value())
    {
        Logger::Error(TAG "Failed to pick next target! this should never happen.");
        return;
    }

    Logger::Debug(TAG "Picked next target '{}' in {} attempts.", m_oNextTarget->m_sName, s_nAttempts + 1);
}

REGISTER_CHAOS_EFFECT(ZTeleportToSightEffect)
