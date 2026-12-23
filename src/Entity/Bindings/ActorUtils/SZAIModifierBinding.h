#pragma once
#include "Entity/Bindings/EntityBinding.h"

#include <Glacier/Enums.h>

// [modules:/zaimodifieractor.class].pc_entitytype
// [modules:/zaimodifierrole.class].pc_entitytype
// [assembly:/templates/gameplay/ai2/actors.template?/npcactor.entitytemplate].pc_entitytype
// Sub-entity _ChaosMod_ActorUtils/AIModifierActor of NPCActor, introduced by patch
// NPCActor/ActorUtils.entity.patch.json in version 1.6.0 of Companion Mod.
struct SZAIModifierActorBinding : public SEntityBinding
{
    using SEntityBinding::SEntityBinding;

    PROPERTY(ZEntityRef, m_pActor); // actor reference, set to parent actor in ActorUtils patch.
    PROPERTY(EAIModifierScope, m_nScope);
    PROPERTY(bool, m_bIgnoreLowNoise);
    PROPERTY(bool, m_bIgnoreSillyHitman);
    PROPERTY(bool, m_bIgnoreAnnoyingHitman);
    PROPERTY(bool, m_bIgnoreDistractions);
    PROPERTY(bool, m_bIgnoreAccidents);
    PROPERTY(bool, m_bIgnoreDeadBodies);
    PROPERTY(bool, m_bDisableDeadBodySensor);
    PROPERTY(bool, m_bIgnoreWeapons);
    PROPERTY(bool, m_bIgnoreTrespassing);
    PROPERTY(bool, m_bIgnoreLockdown);
    PROPERTY(bool, m_bDisableHelpCivilian);
    PROPERTY(bool, m_bNeverSpectate);
    PROPERTY(bool, m_bDeafAndBlind);
    PROPERTY(bool, m_bWantsPrivacy);
    PROPERTY(bool, m_bOneHitpoint);
    PROPERTY(bool, m_bBlockDeadlyThrow);
    PROPERTY(bool, m_bBlockMelee);
    PROPERTY(bool, m_bBlockDeath);
    PROPERTY(bool, m_bSuppressSocialGreeting);

    INPUT_PIN(Set);   // Set the modifiers
    INPUT_PIN(Clear); // Clear the modifiers

    inline void ResetSettings()
    {
        m_nScope = EAIModifierScope::AIMS_Override;
        m_bIgnoreLowNoise = false;
        m_bIgnoreSillyHitman = false;
        m_bIgnoreAnnoyingHitman = false;
        m_bIgnoreDistractions = false;
        m_bIgnoreAccidents = false;
        m_bIgnoreDeadBodies = false;
        m_bDisableDeadBodySensor = false;
        m_bIgnoreWeapons = false;
        m_bIgnoreTrespassing = false;
        m_bIgnoreLockdown = false;
        m_bDisableHelpCivilian = false;
        m_bNeverSpectate = false;
        m_bDeafAndBlind = false;
        m_bWantsPrivacy = false;
        m_bOneHitpoint = false;
        m_bBlockDeadlyThrow = false;
        m_bBlockMelee = false;
        m_bBlockDeath = false;
        m_bSuppressSocialGreeting = false;
    }
};
