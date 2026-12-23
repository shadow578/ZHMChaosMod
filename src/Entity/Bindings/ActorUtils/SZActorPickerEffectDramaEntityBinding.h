#pragma once
#include "Entity/Bindings/EntityBinding.h"

#include <Glacier/ZActor.h>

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

    // The following two pins are forwarded to an internal ZActorPicker (ActorPicker_Self) to facilitate
    // drama effect activation.
    // this is ofc only available when bound to the entity in ActorUtils.
    // "normal" ZActorPickerEffectDrama do *not* expose these pins.
    INPUT_PIN_PARAM(AddActor, TEntityRef<IActor>);    // Add an actor, immediately starting the effect if it wasn't present previously.
    INPUT_PIN_PARAM(RemoveActor, TEntityRef<IActor>); // Remove the actor, making the effect available to re-trigger. This does not stop the effect if it is already playing.

    /**
     * Immediately trigger the effect on the given actor.
     * This method may be called multiple times (after the previous effect has finished) to re-trigger the effect.
     * @param p_rActor The actor to trigger the effect on. Must also expose IActor.
     * @note This is a convenience method that calls RemoveActor and AddActor in sequence.
     * @note Calling this when the effect is already playing may partially restart the effect.
     *       e.g. for deathanimstand_burn, the screams will be re-triggered, but the burning animation will not restart.
     */
    inline void Start(const TEntityRef<ZActor> p_rActor)
    {
        if (const auto s_rIActor = TEntityRef<IActor>(p_rActor.m_entityRef))
        {
            RemoveActor(s_rIActor);
            AddActor(s_rIActor);
        }
    }
};
