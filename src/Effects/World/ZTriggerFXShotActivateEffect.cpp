#include "ZTriggerFXShotActivateEffect.h"

#include <Logging.h>

#include <Glacier/ZSpatialEntity.h>

#include "Registry.h"
#include "Helpers/EntityUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ImGuiExtras.h"

#define TAG "[ZTriggerFXShotActivateEffect] "

void ZTriggerFXShotActivateEffect::OnEnterScene(const std::string_view& p_sScene)
{
    m_aShotActivateEntities.clear();

    for (const auto& s_rEnt : Utils::ZEntityFinder()
                                  .BlueprintResource<"[assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate.entitytemplate].pc_entityblueprint">()
                                  .Find())
    {
        if (auto s_Binding = SFXLogicShotActivateEntityBinding(s_rEnt))
        {
            s_Binding.m_eSubType = SFXLogicShotActivateEntityBinding::ESubType::FX_LOGIC_SHOTACTIVATE;
            m_aShotActivateEntities.push_back(s_Binding);
        }
    }
    const auto s_nShotActivateCount = m_aShotActivateEntities.size();

    for (const auto& s_rEnt : Utils::ZEntityFinder()
                                  .BlueprintResource<"[assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate_simple.entitytemplate].pc_entityblueprint">()
                                  .Find())
    {
        if (auto s_Binding = SFXLogicShotActivateEntityBinding(s_rEnt))
        {
            s_Binding.m_eSubType = SFXLogicShotActivateEntityBinding::ESubType::FX_LOGIC_SHOTACTIVATE_SIMPLE;
            m_aShotActivateEntities.push_back(s_Binding);
        }
    }
    const auto s_nShotActivateSimpleCount = m_aShotActivateEntities.size() - s_nShotActivateCount;

    for (const auto& s_rEnt : Utils::ZEntityFinder()
                                  .BlueprintResource<"[assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate_carfueltank.entitytemplate].pc_entityblueprint">()
                                  .Find())
    {
        if (auto s_Binding = SFXLogicShotActivateEntityBinding(s_rEnt))
        {
            s_Binding.m_eSubType = SFXLogicShotActivateEntityBinding::ESubType::FX_LOGIC_SHOTACTIVATE_FUELTANK;
            m_aShotActivateEntities.push_back(s_Binding);
        }
    }
    const auto s_nShotActivateFueltankCount = m_aShotActivateEntities.size() - s_nShotActivateCount - s_nShotActivateSimpleCount;

    Logger::Debug(TAG "Found {} generic, {} simple and {} fueltank shot activate entities", s_nShotActivateCount, s_nShotActivateSimpleCount, s_nShotActivateFueltankCount);
}

void ZTriggerFXShotActivateEffect::OnClearScene()
{
    m_aShotActivateEntities.clear();
}

bool ZTriggerFXShotActivateEffect::Available() const
{
    return IChaosEffect::Available()
           && m_aShotActivateEntities.size() > 250; // may contain many duds, so keep high threshold.
}

void ZTriggerFXShotActivateEffect::OnDrawDebugUI()
{
    ImGuiEx::DragFloat("Max Distance", &m_fMaxDistance, 1.f, 1000.f);
}

void ZTriggerFXShotActivateEffect::Start()
{
    SMatrix s_mPlayerTrans;
    if (!Utils::GetPlayerTransform(s_mPlayerTrans))
    {
        Logger::Error(TAG "Failed to get player transform!");
        return;
    }

    auto s_nCount = 0;
    for (auto& s_ShotActivateBinding : m_aShotActivateEntities)
    {
        // skip disabled listeners
        const auto s_obEnabled = s_ShotActivateBinding.Enabled;
        if (!s_obEnabled.has_value() || !s_obEnabled.value())
        {
            continue;
        }

        // check if listener is close to player, if not skip it.
        const auto s_obListener = s_ShotActivateBinding.GetListeners();
        if (!s_obListener.has_value())
        {
            // no listeners ?!
            continue;
        }

        auto s_bHasClosebyListener = false;
        for (auto& s_rListener : s_obListener.value())
        {
            const auto s_rSpatial = TEntityRef<ZSpatialEntity>(s_rListener.m_entityRef);
            if (!s_rSpatial)
            {
                continue;
            }

            const auto s_mTrans = s_rSpatial.m_pInterfaceRef->GetObjectToWorldMatrix();
            const auto s_fDistance = float4::Distance(s_mPlayerTrans.Pos, s_mTrans.Pos);
            if (s_fDistance > m_fMaxDistance)
            {
                continue;
            }

            s_bHasClosebyListener = true;
        }

        if (!s_bHasClosebyListener)
        {
            continue;
        }

        s_nCount++;

        // activate the many ways downstream may handle impact events.
        s_ShotActivateBinding.Out_OnActivate();

        if (const auto s_ofFloatValue = s_ShotActivateBinding.FloatValue; s_ofFloatValue.has_value())
        {
            const auto s_fFloatValue = s_ofFloatValue.value();
            if (s_fFloatValue > 0.f)
            {
                s_ShotActivateBinding.Out_FloatValue(std::max(s_fFloatValue, 100.f));
            }
        }

        if (const auto s_obOutputBoolType = s_ShotActivateBinding.OutputBoolType; s_obOutputBoolType.has_value())
        {
            const auto s_bOutputBoolType = s_obOutputBoolType.value();
            if (s_bOutputBoolType)
            {
                s_ShotActivateBinding.Out_BoolValue(true);
            }
        }

        if (s_ShotActivateBinding.m_eSubType != SFXLogicShotActivateEntityBinding::ESubType::FX_LOGIC_SHOTACTIVATE_SIMPLE)
        {
            s_ShotActivateBinding.Out_OnHit();
        }

        if (s_ShotActivateBinding.m_eSubType == SFXLogicShotActivateEntityBinding::ESubType::FX_LOGIC_SHOTACTIVATE)
        {
            s_ShotActivateBinding.Out_OnImpact();
        }
    }

    Logger::Debug(TAG "Activated {} entities", s_nCount);
}

REGISTER_CHAOS_EFFECT(ZTriggerFXShotActivateEffect);
