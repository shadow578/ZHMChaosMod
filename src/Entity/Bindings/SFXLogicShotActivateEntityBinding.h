#pragma once
#include "Entity/Bindings/EntityBinding.h"

#include <Glacier/TArray.h>

class IPhysicsAccessor;

// common binding for all fx_logic_shotactivate* entities.
// valid for:
// [assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate.entitytemplate].pc_entitytype
// [assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate_simple.entitytemplate].pc_entitytype
// [assembly:/_pro/effects/templates/logic/fx_logic_shotactivate.template?/fx_logic_shotactivate_simple.entitytemplate].pc_entitytype
struct SFXLogicShotActivateEntityBinding : public SEntityBinding
{
    using SEntityBinding::SEntityBinding;

    // fx_logic_shotactivate, fx_logic_shotactivate_simple, fx_logic_shotactivate_fueltank
    PROPERTY(bool, Enabled);        // Shot listener enabled?
    PROPERTY(float32, FloatValue);  // Used for FloatValue output pin.
    PROPERTY(bool, OutputBoolType); // Used for BoolValue output pin.
    PROPERTY(bool, m_bOnlyHitman);  // Only listen for shots from Hitman?

    // Entities that listening for shots / impacts. Should generally be spatials
    // PROPERTY_RO(TArray<TEntityRef<IPhysicsAccessor>>, m_Listener);
    // FIXME: *something* breaks the property lookup, so we have to do a manual lookup...
    std::optional<TArray<TEntityRef<IPhysicsAccessor>>> GetListeners() const
    {
        return Utils::GetPropertyWithManualLookupType<TArray<ZEntityRef>, TArray<TEntityRef<IPhysicsAccessor>>>(
            m_rEntity,
            "m_Listener",
            "TArray<TEntityRef<IPhysicsAccessor>>"
        );
    }

    OUTPUT_PIN(OnActivate);                // Signals listener was shot or impacted.
    OUTPUT_PIN_PARAM(FloatValue, float32); // Signals on shot with the value in FloatValue prop.
    OUTPUT_PIN_PARAM(BoolValue, bool);     // Signals on shot with the value in OutputBoolType prop.

    // fx_logic_shotactivate and fx_logic_shotactivate_fueltank
    PROPERTY(float32, DamageThreshold);
    PROPERTY(ZEntityRef, IntersectionVolume);
    PROPERTY(ERenderGlowTypes, SetGlowMode);
    PROPERTY(uint32, ShotsThreshold);
    PROPERTY(float32, m_fEnergyThreshold);
    PROPERTY(float32, m_fShotPenetrationDepth);

    OUTPUT_PIN(OnHit); // Signals listener was shot.

    // fx_logic_shotactivate only
    PROPERTY(bool, m_bAffectedByExplosionEffectRadius);
    PROPERTY(bool, m_bReset);

    // INPUT_PIN(ForceActivate);
    // INPUT_PIN(Enable);
    // INPUT_PIN(Disable);

    OUTPUT_PIN(OnImpact); // Signals listener was impacted.

    // helper for tracking sub-type.
    // tracking must be handled by upstream consumer.
    enum class ESubType
    {
        FX_LOGIC_SHOTACTIVATE,
        FX_LOGIC_SHOTACTIVATE_SIMPLE,
        FX_LOGIC_SHOTACTIVATE_FUELTANK,
    };
    ESubType m_eSubType = ESubType::FX_LOGIC_SHOTACTIVATE;
};
