#pragma once
#include "Entity/Bindings/EntityBinding.h"

// [modules:/zactorpickereffectdrama.class].pc_entitytype
// [assembly:/templates/gameplay/ai2/actors.template?/npcactor.entitytemplate].pc_entitytype
// Sub-entity _ChaosMod_ActorUtils/ActorPickerEffectDrama_Simple of NPCActor, introduced by patch
// NPCActor/ActorUtils.entity.patch.json in version 1.6.0 of Companion Mod.
struct SZActorPickerEffectDramaEntityBinding : public SEntityBinding
{
    using SEntityBinding::SEntityBinding;

    // Drama effect to play on Start.
    // By default, [assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_burn.entitytemplate].pc_entitytemplate is pre-loaded.
    PROPERTY(ZRuntimeResourceID, m_pDramaTemplate);

    // Effect Priority. Default 12500.
    PROPERTY(int32, m_nPriority);

    // Immediately starts the effect on call.
    // ActorUtils handles this via forwarding pin "Pick" on ActorPicker_Self.
    // this is ofc only available when bound to the entity in ActorUtils.
    // FIXME: Start() only works once!
    INPUT_PIN(Start);
};
