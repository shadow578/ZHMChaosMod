#ifdef _DEBUG
#include "ZActorUtilsDbgEffect.h"

#include <imgui.h>

#include <Glacier/ZHitman5.h>
#include <Glacier/ZSpatialEntity.h>

#include "Registry.h"
#include "Helpers/ActorUtils.h"
#include "Helpers/PlayerUtils.h"
#include "Helpers/ImGuiExtras.h"
#include "Helpers/ZResourceProvider.h"

#include <array>
#include <string_view>

using Utils::EActorStateFlags;

#define TAG "[ZActorUtilsDbgEffect] "

void ZActorUtilsDbgEffect::LoadResources()
{
    LoadResourcesForActorPickerEffectDrama();
}

void ZActorUtilsDbgEffect::OnClearScene()
{
    ClearSceneForActorPickerEffectDrama();
}

void ZActorUtilsDbgEffect::OnDrawDebugUI()
{
    if (ImGui::Button("Select Nearest Actor"))
    {
        SMatrix s_mPlayerTransform;
        if (Utils::GetPlayerTransform(s_mPlayerTransform))
        {
            const auto s_vPlayerPosition = s_mPlayerTransform.Pos;
            if (const auto s_aNearby = Utils::GetNearbyActors(s_vPlayerPosition, 1); !s_aNearby.empty())
            {
                m_rTargetActor = s_aNearby.front().first;
            }
        }
    }

    ImGui::TextUnformatted(fmt::format("Selected Actor: {}", m_rTargetActor ? m_rTargetActor.m_pInterfaceRef->GetActorName() : "<none>").c_str());
    if (!m_rTargetActor)
    {
        return;
    }

    DrawUIForSDKActorUtils();
    DrawUIForActorAIPerceptibilityDisabled();
    DrawUIForActorPickerEffectDrama();
    DrawUIForActorProxy();
    DrawUIForAIGoal();
    DrawUIForAIModifier();
    DrawUIForRagdollAttacher();
    DrawUIForSpeakEntity();
}

#pragma region ActorUtils
void ZActorUtilsDbgEffect::DrawUIForSDKActorUtils()
{
    ImGui::PushID("##actor_utils");

    if (ImGui::CollapsingHeader("ActorUtils"))
    {

        ImGui::SeparatorText("EActorStateFlags");
        ImGui::BeginDisabled();

        const auto s_eState = Utils::GetActorState(m_rTargetActor);

#define AU_STATE_UI(FLAG)                                           \
    {                                                               \
        auto s_bFlag = HasFlag(s_eState, EActorStateFlags::##FLAG); \
        ImGui::Checkbox("EActorStateFlags::" #FLAG, &s_bFlag);      \
    }

        AU_STATE_UI(Enabled);
        AU_STATE_UI(Alive);
        AU_STATE_UI(Pacified);
        AU_STATE_UI(Dead);
        AU_STATE_UI(Armed);

#undef AU_STATE_UI

        ImGui::EndDisabled();
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region ActorPickerEffectDrama
constexpr auto g_asEffectDramaResourcePaths = std::to_array<std::string_view>( //
    {
        // CHUNK0 super -> all
        "[assembly:/_pro/design/gamecore/deatheffects.template?/animstand_poison_sick.entitytemplate].pc_entitytype",                        // actor gets sick, seeks bathroom (like poisoned by rat poison).
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_burn.entitytemplate].pc_entitytemplate",                      // actor burns (~10s) and dies (like colorado Wicker Man easter egg). death is considered accident.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_electric_gecko_artexhibit.entitytemplate].pc_entitytemplate", // actor is electrocuted (~8s) and dies.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_electric.entitytemplate].pc_entitytemplate",                  // variation of above, looks almost identical.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_piano.entitytemplate].pc_entitytype",                         // actor gets knocked out by piano case, is pacified.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimstand_poison.entitytemplate].pc_entitytemplate",                    // actor is killed by fast-acting poison, dies instantly.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/pacifyanim_dart.entitytemplate].pc_entitytype",                              // actor is hit by dart (dart gun), is pacified. Dart is invisible.
        "[assembly:/_pro/design/gamecore/deatheffects.template?/pacifyanimstand_bananaslip.entitytemplate].pc_entitytype",                   // actor slips on a (invisible) banana peel, is pacified.

        // CHUNK8 legacy -> season 1 & 2
        "[assembly:/_pro/design/gamecore/deatheffects.template?/pacifyanimstand_high_joint.entitytemplate].pc_entitytemplate", // idk, actor is pacified.

        // CHUNK21 -> season 1
        "[assembly:/_pro/design/gamecore/deatheffects.template?/pacifyanimatrium.entitytemplate].pc_entitytemplate", // actor starts coughing, then is pacified.

        // CHUNK22 hokkaido
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimsauna.entitytemplate].pc_entitytemplate",         // actor dies of heat (sauna kill in hokkaido).
        "[assembly:/_pro/design/gamecore/deatheffects.template?/deathanimsit_sick_unnoticed.entitytemplate].pc_entitytype" // actor dies of poison while sitting, remains seated after death.
    }
);

void ZActorUtilsDbgEffect::LoadResourcesForActorPickerEffectDrama()
{
    m_apEffectDramaResources.clear();

    for (const auto& s_sResourcePath : g_asEffectDramaResourcePaths)
    {
        m_apEffectDramaResources.push_back(ZResourceProvider::Create(std::string(s_sResourcePath)));
    }
}

void ZActorUtilsDbgEffect::ClearSceneForActorPickerEffectDrama()
{
    m_apEffectDramaResources.clear();
}

void ZActorUtilsDbgEffect::DrawUIForActorPickerEffectDrama()
{
    ImGui::PushID("##actor_aui_picker_effect_drama");
    if (ImGui::CollapsingHeader("ActorPickerEffectDrama"))
    {
        auto s_Binding = GetActorPickerEffectDramaBinding(m_rTargetActor);
        if (!s_Binding)
        {
            ImGui::TextUnformatted("ActorPickerEffectDrama binding not available for target.");
            ImGui::PopID();
            return;
        }

        auto s_nPriority = s_Binding.m_nPriority.value_or(0);
        if (ImGui::InputInt("m_nPriority", &s_nPriority))
        {
            s_Binding.m_nPriority = s_nPriority;
        }

        for (const auto& s_pResource : m_apEffectDramaResources)
        {
            const auto s_bAvailable = s_pResource->IsAvailable();
            if (!s_bAvailable)
            {
                ImGui::BeginDisabled();
            }

            if (ImGui::Button(fmt::format("Start {}", s_pResource->GetResourcePath()).c_str()))
            {
                s_Binding.m_pDramaTemplate = s_pResource->GetResourceID();
                s_Binding.Start(m_rTargetActor);
            }

            if (!s_bAvailable)
            {
                ImGui::EndDisabled();
            }
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region ActorAIPerceptibilityDisabled
void ZActorUtilsDbgEffect::DrawUIForActorAIPerceptibilityDisabled()
{
    ImGui::PushID("##actor_aui_perceptibility_disabled");

    if (ImGui::CollapsingHeader("ActorAIPerceptibilityDisabled"))
    {
        auto s_ActorAIPerceptibilityDisabledBinding = GetActorAIPerceptibilityDisabledBinding(m_rTargetActor);

        auto s_bDisablePerceptibility = s_ActorAIPerceptibilityDisabledBinding.m_bDisablePerceptibility.value_or(false);
        if (ImGui::Checkbox("s_bDisablePerceptibility", &s_bDisablePerceptibility))
        {
            s_ActorAIPerceptibilityDisabledBinding.m_bDisablePerceptibility = s_bDisablePerceptibility;
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region ActorProxy
// list of all EDamageEvent values and their string names
static const std::map<EDamageEvent, std::string> g_mDamageEvents = {
    {EDamageEvent::eDE_UNDEFINED, "eDE_UNDEFINED"},
    {EDamageEvent::eDE_InCloset, "eDE_InCloset"},
    {EDamageEvent::eDE_Subdue, "eDE_Subdue"},
    {EDamageEvent::eDE_CloseCombat, "eDE_CloseCombat"},
    {EDamageEvent::eDE_PushOver, "eDE_PushOver"},
    {EDamageEvent::eDE_KickDownStairs, "eDE_KickDownStairs"},
    {EDamageEvent::eDE_DeadlyThrow, "eDE_DeadlyThrow"},
    {EDamageEvent::eDE_Shoot, "eDE_Shoot"},
    {EDamageEvent::eDE_Sedated, "eDE_Sedated"},
    {EDamageEvent::eDE_InstantTakeDown, "eDE_InstantTakeDown"},
    {EDamageEvent::eDE_CoupDeGrace, "eDE_CoupDeGrace"},
    {EDamageEvent::eDE_ContextKill, "eDE_ContextKill"},
    {EDamageEvent::eDE_Garotte, "eDE_Garotte"},
    {EDamageEvent::eDE_Poison, "eDE_Poison"},
    {EDamageEvent::eDE_Electric, "eDE_Electric"},
    {EDamageEvent::eDE_SuspendedObject, "eDE_SuspendedObject"},
    {EDamageEvent::eDE_Burn, "eDE_Burn"},
    {EDamageEvent::eDE_Drop, "eDE_Drop"},
    {EDamageEvent::eDE_Drown, "eDE_Drown"},
};

// list of all EDeathBehavior values and their string names
static const std::map<EDeathBehavior, std::string> g_mDeathBehaviours = {
    {EDeathBehavior::eDB_IMPACT_ANIM, "eDB_IMPACT_ANIM"},
    {EDeathBehavior::eDB_NO_IMPACT_ANIM, "eDB_NO_IMPACT_ANIM"},
    {EDeathBehavior::eDB_NO_VELOCITY, "eDB_NO_VELOCITY"},
    {EDeathBehavior::eDB_NO_RAGDOLL, "eDB_NO_RAGDOLL"}
};

void ZActorUtilsDbgEffect::DrawUIForActorProxy()
{
    ImGui::PushID("##actor_proxy");

    if (ImGui::CollapsingHeader("ActorProxy"))
    {
        auto s_ActorProxyBinding = GetActorProxyBinding(m_rTargetActor);

        const auto s_eDamageEvent = s_ActorProxyBinding.m_eDamageEvent.value_or(EDamageEvent::eDE_UNDEFINED);
        if (ImGui::BeginCombo("m_eDamageEvent", g_mDamageEvents.at(s_eDamageEvent).c_str()))
        {
            for (auto [s_eDef, s_sName] : g_mDamageEvents)
            {
                if (ImGui::Selectable(
                        s_sName.c_str(),
                        s_eDef == s_eDamageEvent
                    ))
                {
                    s_ActorProxyBinding.m_eDamageEvent = s_eDef;
                }
            }

            ImGui::EndCombo();
        }

        const auto s_eDeathBehaviour = s_ActorProxyBinding.m_eDeathBehavior.value_or(EDeathBehavior::eDB_IMPACT_ANIM);
        if (ImGui::BeginCombo("m_eDeathBehavior", g_mDeathBehaviours.at(s_eDeathBehaviour).c_str()))
        {
            for (auto [s_eDef, s_sName] : g_mDeathBehaviours)
            {
                if (ImGui::Selectable(
                        s_sName.c_str(),
                        s_eDef == s_eDeathBehaviour
                    ))
                {
                    s_ActorProxyBinding.m_eDeathBehavior = s_eDef;
                }
            }

            ImGui::EndCombo();
        }

        auto s_bMarkBodyBagAsKnown = s_ActorProxyBinding.m_bMarkBodyBagAsKnown.value_or(false);
        if (ImGui::Checkbox("s_bMarkBodyBagAsKnown", &s_bMarkBodyBagAsKnown))
        {
            s_ActorProxyBinding.m_bMarkBodyBagAsKnown = s_bMarkBodyBagAsKnown;
        }

#define ACTOR_PROXY_ACTION_UI(PIN) \
    if (ImGui::Button(#PIN))       \
    {                              \
        s_ActorProxyBinding.PIN(); \
    }

        ACTOR_PROXY_ACTION_UI(Enable);
        ACTOR_PROXY_ACTION_UI(Disable);
        ACTOR_PROXY_ACTION_UI(KillActor);
        ACTOR_PROXY_ACTION_UI(PacifyActor);
        ACTOR_PROXY_ACTION_UI(KillUnnoticed);
        ACTOR_PROXY_ACTION_UI(KillByAccident);
        ACTOR_PROXY_ACTION_UI(KillNotHitman);
        ACTOR_PROXY_ACTION_UI(PacifyByAccident);
        ACTOR_PROXY_ACTION_UI(ReviveActor);
        ACTOR_PROXY_ACTION_UI(DyingStart);
        ACTOR_PROXY_ACTION_UI(AccidentStart);
        ACTOR_PROXY_ACTION_UI(AccidentEnd);
        ACTOR_PROXY_ACTION_UI(ContextKillStart);
        ACTOR_PROXY_ACTION_UI(ContextKillEnd);
        ACTOR_PROXY_ACTION_UI(AccidentEndPacify);
        ACTOR_PROXY_ACTION_UI(StopSpeak);
        ACTOR_PROXY_ACTION_UI(RuinDisguise);
        ACTOR_PROXY_ACTION_UI(MakeBodyKnown);
        ACTOR_PROXY_ACTION_UI(BagAndTag);

#undef ACTOR_PROXY_ACTION_UI

        if (ImGui::Button("Pacify All"))
        {
            for (const auto& s_rActor : Utils::GetActors(
                     EActorStateFlags::Enabled,
                     EActorStateFlags::Dead | EActorStateFlags::Pacified
                 ))
            {
                if (auto s_ActorProxyBinding = GetActorProxyBinding(s_rActor))
                {
                    s_ActorProxyBinding.PacifyActor();
                }
            }
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region AIGoal
// list of all EAIGoal values and their string names
static const std::map<EAIGoal, std::string> g_mAiGoals = {
    {EAIGoal::AIG_Kill, "AIG_Kill"},
    {EAIGoal::AIG_Arrest, "AIG_Arrest"},
    {EAIGoal::AIG_FightSniper, "AIG_FightSniper"},
    {EAIGoal::AIG_HelpCivilian, "AIG_HelpCivilian"},
    {EAIGoal::AIG_HelpCivilianWeapon, "AIG_HelpCivilianWeapon"},
    {EAIGoal::AIG_Investigate, "AIG_Investigate"},
    {EAIGoal::AIG_InvestigateDisguise, "AIG_InvestigateDisguise"},
    {EAIGoal::AIG_StandOffInvestigateDisguise, "AIG_StandOffInvestigateDisguise"},
    {EAIGoal::AIG_InvestigateDeadBody, "AIG_InvestigateDeadBody"},
    {EAIGoal::AIG_HandleTrespasser, "AIG_HandleTrespasser"},
    {EAIGoal::AIG_InvestigateCautious, "AIG_InvestigateCautious"},
    {EAIGoal::AIG_HandleDistraction, "AIG_HandleDistraction"},
    {EAIGoal::AIG_AssistDistraction, "AIG_AssistDistraction"},
    {EAIGoal::AIG_GuardAssistDistraction, "AIG_GuardAssistDistraction"},
    {EAIGoal::AIG_HandleSuitcase, "AIG_HandleSuitcase"},
    {EAIGoal::AIG_InvestigateWeapon, "AIG_InvestigateWeapon"},
    {EAIGoal::AIG_DetectedInPrivate, "AIG_DetectedInPrivate"},
    {EAIGoal::AIG_RecoverUnconscious, "AIG_RecoverUnconscious"},
    {EAIGoal::AIG_RecoverUnconsciousAlerted, "AIG_RecoverUnconsciousAlerted"},
    {EAIGoal::AIG_DeliverWeapon, "AIG_DeliverWeapon"},
    {EAIGoal::AIG_AvoidExplosion, "AIG_AvoidExplosion"},
    {EAIGoal::AIG_Hunt, "AIG_Hunt"},
    {EAIGoal::AIG_Frisk, "AIG_Frisk"},
    {EAIGoal::AIG_GuardBody, "AIG_GuardBody"},
    {EAIGoal::AIG_DragBody, "AIG_DragBody"},
    {EAIGoal::AIG_LookAtAccident, "AIG_LookAtAccident"},
    {EAIGoal::AIG_Sentry, "AIG_Sentry"},
    {EAIGoal::AIG_HelpGeneric, "AIG_HelpGeneric"},
    {EAIGoal::AIG_Evacuate, "AIG_Evacuate"},
    {EAIGoal::AIG_Entourage, "AIG_Entourage"},
    {EAIGoal::AIG_AvoidDangerousArea, "AIG_AvoidDangerousArea"},
    {EAIGoal::AIG_Spectator, "AIG_Spectator"},
    {EAIGoal::AIG_Infected, "AIG_Infected"},
    {EAIGoal::AIG_SC_Combat, "AIG_SC_Combat"},
    {EAIGoal::AIG_SC_Alerted, "AIG_SC_Alerted"},
    {EAIGoal::AIG_None, "AIG_None"}
};

void ZActorUtilsDbgEffect::DrawUIForAIGoal()
{
    ImGui::PushID("##ai_goal");

    if (ImGui::CollapsingHeader("AIGoal"))
    {
        auto s_AIGoalBinding = GetAIGoalBinding(m_rTargetActor);

        const auto s_eGoal = s_AIGoalBinding.m_goal.value_or(EAIGoal::AIG_Kill);
        if (ImGui::BeginCombo("m_goal", g_mAiGoals.at(s_eGoal).c_str()))
        {
            for (auto [s_eDef, s_sName] : g_mAiGoals)
            {
                if (ImGui::Selectable(
                        s_sName.c_str(),
                        s_eDef == s_eGoal
                    ))
                {
                    s_AIGoalBinding.m_goal = s_eDef;
                }
            }

            ImGui::EndCombo();
        }

        if (ImGui::Button("Renew"))
        {
            s_AIGoalBinding.Renew();
        }

        if (ImGui::Button("Expire"))
        {
            s_AIGoalBinding.Expire();
        }

        if (ImGui::Button("Set target to player"))
        {
            const auto s_rPlayer = Utils::GetLocalPlayer();
            s_AIGoalBinding.m_rTarget = s_rPlayer.m_entityRef;
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region AIModifier
void ZActorUtilsDbgEffect::DrawUIForAIModifier()
{
    ImGui::PushID("##ai_modifier");

    if (ImGui::CollapsingHeader("AIModifier"))
    {
        auto s_AiModifierBinding = GetAIModifierBinding(m_rTargetActor);

#define AI_MODIFIER_UI(NAME)                                       \
    {                                                              \
        auto s_bActive = s_AiModifierBinding.NAME.value_or(false); \
        if (ImGui::Checkbox(#NAME, &s_bActive))                    \
        {                                                          \
            s_AiModifierBinding.NAME = s_bActive;                  \
        }                                                          \
    }

        AI_MODIFIER_UI(m_bIgnoreLowNoise);
        AI_MODIFIER_UI(m_bIgnoreSillyHitman);
        AI_MODIFIER_UI(m_bIgnoreAnnoyingHitman);
        AI_MODIFIER_UI(m_bIgnoreDistractions);
        AI_MODIFIER_UI(m_bIgnoreAccidents);
        AI_MODIFIER_UI(m_bIgnoreDeadBodies);
        AI_MODIFIER_UI(m_bDisableDeadBodySensor);
        AI_MODIFIER_UI(m_bIgnoreWeapons);
        AI_MODIFIER_UI(m_bIgnoreTrespassing);
        AI_MODIFIER_UI(m_bIgnoreLockdown);
        AI_MODIFIER_UI(m_bDisableHelpCivilian);
        AI_MODIFIER_UI(m_bNeverSpectate);
        AI_MODIFIER_UI(m_bDeafAndBlind);
        AI_MODIFIER_UI(m_bWantsPrivacy);
        AI_MODIFIER_UI(m_bOneHitpoint);
        AI_MODIFIER_UI(m_bBlockDeadlyThrow);
        AI_MODIFIER_UI(m_bBlockMelee);
        AI_MODIFIER_UI(m_bBlockDeath);
        AI_MODIFIER_UI(m_bSuppressSocialGreeting);

#undef AI_MODIFIER_UI

        if (ImGui::Button("Set"))
        {
            s_AiModifierBinding.Set();
        }

        if (ImGui::Button("Clear"))
        {
            s_AiModifierBinding.Clear();
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region RagdollAttacher
void ZActorUtilsDbgEffect::DrawUIForRagdollAttacher()
{
    ImGui::PushID("##ragdoll_attacher");

    if (ImGui::CollapsingHeader("RagdollAttacher"))
    {
        auto s_RagdollAttacherBinding = GetRagdollAttacherBinding(m_rTargetActor);

        if (ImGui::Button("Move Linked to Player"))
        {
            SMatrix s_mPlayerTransform;
            if (Utils::GetPlayerTransform(s_mPlayerTransform))
            {
                if (auto s_rSpatial = s_RagdollAttacherBinding.QuerySpatial())
                {
                    s_mPlayerTransform.Pos += s_mPlayerTransform.Up * 2.f;
                    s_rSpatial.m_pInterfaceRef->SetObjectToWorldMatrixFromEditor(s_mPlayerTransform);
                }
            }
        }

        if (ImGui::Button("Attach"))
        {
            s_RagdollAttacherBinding.Attach();
        }

        if (ImGui::Button("Detach"))
        {
            s_RagdollAttacherBinding.Detach();
        }
    }

    ImGui::PopID();
}
#pragma endregion

#pragma region SpeakEntity
// list of all EActorSoundDefs values and their string names
static const std::map<EActorSoundDefs, std::string> g_mSoundDefs = {
    {EActorSoundDefs::_NoSound, "_NoSound"},
    {EActorSoundDefs::Dth_BrkNck, "Dth_BrkNck"},
    {EActorSoundDefs::Dth_Fll, "Dth_Fll"},
    {EActorSoundDefs::Dth_GnSht, "Dth_GnSht"},
    {EActorSoundDefs::Dth_HdSht, "Dth_HdSht"},
    {EActorSoundDefs::Dth_Mpct, "Dth_Mpct"},
    {EActorSoundDefs::Dth_SltThrt, "Dth_SltThrt"},
    {EActorSoundDefs::Dth_Strngl, "Dth_Strngl"},
    {EActorSoundDefs::Dth_Xplo, "Dth_Xplo"},
    {EActorSoundDefs::Dth_PrpF, "Dth_PrpF"},
    {EActorSoundDefs::Dth_Electro, "Dth_Electro"},
    {EActorSoundDefs::Dth_Burn, "Dth_Burn"},
    {EActorSoundDefs::Dth_Crush, "Dth_Crush"},
    {EActorSoundDefs::Dth_Scrm, "Dth_Scrm"},
    {EActorSoundDefs::Dth_Hrt, "Dth_Hrt"},
    {EActorSoundDefs::Dth_SrpsGrab, "Dth_SrpsGrab"},
    {EActorSoundDefs::Dth_HumShldStrain, "Dth_HumShldStrain"},
    {EActorSoundDefs::Dth_Snore, "Dth_Snore"},
    {EActorSoundDefs::Dth_Groan, "Dth_Groan"},
    {EActorSoundDefs::Dth_Dump, "Dth_Dump"},
    {EActorSoundDefs::Dth_PrpTssFrntAck, "Dth_PrpTssFrntAck"},
    {EActorSoundDefs::Dth_Headlock, "Dth_Headlock"},
    {EActorSoundDefs::Dth_Blinded, "Dth_Blinded"},
    {EActorSoundDefs::Dth_BeeSting, "Dth_BeeSting"},
    {EActorSoundDefs::Dth_Grab, "Dth_Grab"},
    {EActorSoundDefs::Gen_Grt47, "Gen_Grt47"},
    {EActorSoundDefs::Gen_GrtGrd47WGun, "Gen_GrtGrd47WGun"},
    {EActorSoundDefs::Gen_GrtTrgt, "Gen_GrtTrgt"},
    {EActorSoundDefs::Gen_GrtTrgtRsp, "Gen_GrtTrgtRsp"},
    {EActorSoundDefs::Gen_NPC2NPCGrt, "Gen_NPC2NPCGrt"},
    {EActorSoundDefs::Gen_NPC2NPCRsp, "Gen_NPC2NPCRsp"},
    {EActorSoundDefs::Gen_GtHlp, "Gen_GtHlp"},
    {EActorSoundDefs::Gen_GtHlpLd, "Gen_GtHlpLd"},
    {EActorSoundDefs::Gen_GtHlp47Knwn, "Gen_GtHlp47Knwn"},
    {EActorSoundDefs::Gen_Mssng, "Gen_Mssng"},
    {EActorSoundDefs::Gen_HMHere, "Gen_HMHere"},
    {EActorSoundDefs::Gen_HMThere, "Gen_HMThere"},
    {EActorSoundDefs::Gen_SrpsLow, "Gen_SrpsLow"},
    {EActorSoundDefs::Gen_SrpsLowShort, "Gen_SrpsLowShort"},
    {EActorSoundDefs::Gen_Srps, "Gen_Srps"},
    {EActorSoundDefs::Gen_SrpsLd, "Gen_SrpsLd"},
    {EActorSoundDefs::Gen_StndRsp, "Gen_StndRsp"},
    {EActorSoundDefs::Gen_Stop, "Gen_Stop"},
    {EActorSoundDefs::Gen_StopLd, "Gen_StopLd"},
    {EActorSoundDefs::Gen_Reveal, "Gen_Reveal"},
    {EActorSoundDefs::Gen_ThumbsUp, "Gen_ThumbsUp"},
    {EActorSoundDefs::Gen_BrknAck, "Gen_BrknAck"},
    {EActorSoundDefs::Gen_Ack, "Gen_Ack"},
    {EActorSoundDefs::Gen_AckLd, "Gen_AckLd"},
    {EActorSoundDefs::Gen_AckNtnse, "Gen_AckNtnse"},
    {EActorSoundDefs::Gen_BumpAck, "Gen_BumpAck"},
    {EActorSoundDefs::Gen_Curse, "Gen_Curse"},
    {EActorSoundDefs::Gen_CurseLow, "Gen_CurseLow"},
    {EActorSoundDefs::Gen_DrpGun, "Gen_DrpGun"},
    {EActorSoundDefs::Gen_DrpCase, "Gen_DrpCase"},
    {EActorSoundDefs::Gen_CoinCurse, "Gen_CoinCurse"},
    {EActorSoundDefs::Gen_TransportGreet, "Gen_TransportGreet"},
    {EActorSoundDefs::Gen_Thanks, "Gen_Thanks"},
    {EActorSoundDefs::Gen_ReturnItem2Guard, "Gen_ReturnItem2Guard"},
    {EActorSoundDefs::Gen_NoWay1, "Gen_NoWay1"},
    {EActorSoundDefs::Gen_NoWay2Kidding, "Gen_NoWay2Kidding"},
    {EActorSoundDefs::Gen_NoWay3Joke, "Gen_NoWay3Joke"},
    {EActorSoundDefs::Gen_NoWay44Real, "Gen_NoWay44Real"},
    {EActorSoundDefs::Gen_NoWay5DntBeliv, "Gen_NoWay5DntBeliv"},
    {EActorSoundDefs::Gen_NoWay6Serious, "Gen_NoWay6Serious"},
    {EActorSoundDefs::Gen_NoWay7Horrible, "Gen_NoWay7Horrible"},
    {EActorSoundDefs::Gen_Way1, "Gen_Way1"},
    {EActorSoundDefs::Gen_Way2Kidding, "Gen_Way2Kidding"},
    {EActorSoundDefs::Gen_Way3Joke, "Gen_Way3Joke"},
    {EActorSoundDefs::Gen_Way44Real, "Gen_Way44Real"},
    {EActorSoundDefs::Gen_Way5DntBeliv, "Gen_Way5DntBeliv"},
    {EActorSoundDefs::Gen_Way6Serious, "Gen_Way6Serious"},
    {EActorSoundDefs::Gen_Way7Horrible, "Gen_Way7Horrible"},
    {EActorSoundDefs::Gen_NkdRunAck, "Gen_NkdRunAck"},
    {EActorSoundDefs::Gen_Grasp, "Gen_Grasp"},
    {EActorSoundDefs::Gen_Amused, "Gen_Amused"},
    {EActorSoundDefs::Gen_Annoyed, "Gen_Annoyed"},
    {EActorSoundDefs::Gen_BdygrdArrive, "Gen_BdygrdArrive"},
    {EActorSoundDefs::Gen_BdygrdMovOut, "Gen_BdygrdMovOut"},
    {EActorSoundDefs::Gen_GiveUp, "Gen_GiveUp"},
    {EActorSoundDefs::Gen_Off, "Gen_Off"},
    {EActorSoundDefs::Gen_On, "Gen_On"},
    {EActorSoundDefs::Gen_PanicLow, "Gen_PanicLow"},
    {EActorSoundDefs::Gen_Sick, "Gen_Sick"},
    {EActorSoundDefs::Gen_SmellAck, "Gen_SmellAck"},
    {EActorSoundDefs::Gen_SmrtPhnAct, "Gen_SmrtPhnAct"},
    {EActorSoundDefs::Gen_PhoneAct, "Gen_PhoneAct"},
    {EActorSoundDefs::Gen_OutbreakInfect, "Gen_OutbreakInfect"},
    {EActorSoundDefs::Gen_OutbreakSick, "Gen_OutbreakSick"},
    {EActorSoundDefs::Gen_OutbreakWhine, "Gen_OutbreakWhine"},
    {EActorSoundDefs::Gtag, "Gtag"},
    {EActorSoundDefs::ClsCmbt_Ack, "ClsCmbt_Ack"},
    {EActorSoundDefs::ClsCmbt_Tnt, "ClsCmbt_Tnt"},
    {EActorSoundDefs::Cmbt_BackupCll, "Cmbt_BackupCll"},
    {EActorSoundDefs::Cmbt_BadDsg, "Cmbt_BadDsg"},
    {EActorSoundDefs::Cmbt_Beg, "Cmbt_Beg"},
    {EActorSoundDefs::Cmbt_ClsAck, "Cmbt_ClsAck"},
    {EActorSoundDefs::Cmbt_Fire, "Cmbt_Fire"},
    {EActorSoundDefs::Cmbt_FireLdr, "Cmbt_FireLdr"},
    {EActorSoundDefs::Cmbt_GtHit, "Cmbt_GtHit"},
    {EActorSoundDefs::Cmbt_HitHM, "Cmbt_HitHM"},
    {EActorSoundDefs::Cmbt_HMClsCmbtAck, "Cmbt_HMClsCmbtAck"},
    {EActorSoundDefs::Cmbt_HMCvr, "Cmbt_HMCvr"},
    {EActorSoundDefs::Cmbt_HMFire, "Cmbt_HMFire"},
    {EActorSoundDefs::Cmbt_HMFlnk, "Cmbt_HMFlnk"},
    {EActorSoundDefs::Cmbt_HMHeadPopr, "Cmbt_HMHeadPopr"},
    {EActorSoundDefs::Cmbt_HMKll, "Cmbt_HMKll"},
    {EActorSoundDefs::Cmbt_HMKllCiv, "Cmbt_HMKllCiv"},
    {EActorSoundDefs::Cmbt_HMKllName, "Cmbt_HMKllName"},
    {EActorSoundDefs::Cmbt_HMKllPrpTss, "Cmbt_HMKllPrpTss"},
    {EActorSoundDefs::Cmbt_HMMssTnt, "Cmbt_HMMssTnt"},
    {EActorSoundDefs::Cmbt_HMShrpShtr, "Cmbt_HMShrpShtr"},
    {EActorSoundDefs::Cmbt_HMSpttd, "Cmbt_HMSpttd"},
    {EActorSoundDefs::Cmbt_HMVnshd, "Cmbt_HMVnshd"},
    {EActorSoundDefs::Cmbt_Hold, "Cmbt_Hold"},
    {EActorSoundDefs::Cmbt_HoldLdr, "Cmbt_HoldLdr"},
    {EActorSoundDefs::Cmbt_HumShldRls1, "Cmbt_HumShldRls1"},
    {EActorSoundDefs::Cmbt_HumShldRls2, "Cmbt_HumShldRls2"},
    {EActorSoundDefs::Cmbt_HumShldRls3, "Cmbt_HumShldRls3"},
    {EActorSoundDefs::Cmbt_HumShldRlsFem1, "Cmbt_HumShldRlsFem1"},
    {EActorSoundDefs::Cmbt_HumShldRlsFem2, "Cmbt_HumShldRlsFem2"},
    {EActorSoundDefs::Cmbt_HumShldRlsFem3, "Cmbt_HumShldRlsFem3"},
    {EActorSoundDefs::Cmbt_HumShldVctm, "Cmbt_HumShldVctm"},
    {EActorSoundDefs::Cmbt_HumShldLdr, "Cmbt_HumShldLdr"},
    {EActorSoundDefs::Cmbt_LngLst, "Cmbt_LngLst"},
    {EActorSoundDefs::Cmbt_LngLstRsp, "Cmbt_LngLstRsp"},
    {EActorSoundDefs::Cmbt_LstMnStn, "Cmbt_LstMnStn"},
    {EActorSoundDefs::Cmbt_LstSght, "Cmbt_LstSght"},
    {EActorSoundDefs::Cmbt_LstSghtRsp, "Cmbt_LstSghtRsp"},
    {EActorSoundDefs::Cmbt_NdrAttck, "Cmbt_NdrAttck"},
    {EActorSoundDefs::Cmbt_Relod, "Cmbt_Relod"},
    {EActorSoundDefs::Cmbt_Scrm, "Cmbt_Scrm"},
    {EActorSoundDefs::Cmbt_ThrowFlash, "Cmbt_ThrowFlash"},
    {EActorSoundDefs::Cmbt_ThrowFlashMiss, "Cmbt_ThrowFlashMiss"},
    {EActorSoundDefs::Cmbt_ThrowFlashMiss2, "Cmbt_ThrowFlashMiss2"},
    {EActorSoundDefs::Cmbt_ThrowFlashWin, "Cmbt_ThrowFlashWin"},
    {EActorSoundDefs::Cmbt_ThrowFlashWin2, "Cmbt_ThrowFlashWin2"},
    {EActorSoundDefs::Cmbt_TkDwnLdr, "Cmbt_TkDwnLdr"},
    {EActorSoundDefs::Cmbt_VntAck, "Cmbt_VntAck"},
    {EActorSoundDefs::Cmbt_Whmp, "Cmbt_Whmp"},
    {EActorSoundDefs::Cmbt_StalemateHold, "Cmbt_StalemateHold"},
    {EActorSoundDefs::Cmbt_StalemateTnt, "Cmbt_StalemateTnt"},
    {EActorSoundDefs::Cmbt_TriggerTheAlarm, "Cmbt_TriggerTheAlarm"},
    {EActorSoundDefs::Cmbt_47Mpty, "Cmbt_47Mpty"},
    {EActorSoundDefs::Cmbt_47SuperSize, "Cmbt_47SuperSize"},
    {EActorSoundDefs::Evac_PrtTrgtSolo, "Evac_PrtTrgtSolo"},
    {EActorSoundDefs::Evac_PrtTrgtAck, "Evac_PrtTrgtAck"},
    {EActorSoundDefs::Evac_PrtTrgtAckLdr, "Evac_PrtTrgtAckLdr"},
    {EActorSoundDefs::Evac_PrtTrgtEscrt, "Evac_PrtTrgtEscrt"},
    {EActorSoundDefs::Evac_PrtTrgtStop, "Evac_PrtTrgtStop"},
    {EActorSoundDefs::Evac_PrtTrgtStnd, "Evac_PrtTrgtStnd"},
    {EActorSoundDefs::Evac_PrtTrgtStndRsp, "Evac_PrtTrgtStndRsp"},
    {EActorSoundDefs::Evac_Cornered, "Evac_Cornered"},
    {EActorSoundDefs::Evac_MovOut, "Evac_MovOut"},
    {EActorSoundDefs::Evac_PathChange, "Evac_PathChange"},
    {EActorSoundDefs::Evac_PeelOff, "Evac_PeelOff"},
    {EActorSoundDefs::Evac_LastPeelOff, "Evac_LastPeelOff"},
    {EActorSoundDefs::Evac_ShltrArrv, "Evac_ShltrArrv"},
    {EActorSoundDefs::Evac_ShltrBad, "Evac_ShltrBad"},
    {EActorSoundDefs::Evac_ShltrLdr, "Evac_ShltrLdr"},
    {EActorSoundDefs::Evac_ShltrRsp, "Evac_ShltrRsp"},
    {EActorSoundDefs::Evac_TrgtHitRsp, "Evac_TrgtHitRsp"},
    {EActorSoundDefs::AvoidXplo_Ack, "AvoidXplo_Ack"},
    {EActorSoundDefs::AvoidXplo_Stnd, "AvoidXplo_Stnd"},
    {EActorSoundDefs::Ar_47BadAction, "Ar_47BadAction"},
    {EActorSoundDefs::Ar_47X, "Ar_47X"},
    {EActorSoundDefs::Ar_BadDsg, "Ar_BadDsg"},
    {EActorSoundDefs::Ar_BlmeKll, "Ar_BlmeKll"},
    {EActorSoundDefs::Ar_BlameKnckDwn, "Ar_BlameKnckDwn"},
    {EActorSoundDefs::Ar_BlameKnckDwnPT, "Ar_BlameKnckDwnPT"},
    {EActorSoundDefs::Ar_BlameKllPT, "Ar_BlameKllPT"},
    {EActorSoundDefs::Ar_47BadActionPT, "Ar_47BadActionPT"},
    {EActorSoundDefs::Ar_DrgBody, "Ar_DrgBody"},
    {EActorSoundDefs::Ar_FkeSrrdrTnt, "Ar_FkeSrrdrTnt"},
    {EActorSoundDefs::Ar_HMDoor, "Ar_HMDoor"},
    {EActorSoundDefs::Ar_Strangle, "Ar_Strangle"},
    {EActorSoundDefs::Ar_Trspss, "Ar_Trspss"},
    {EActorSoundDefs::Ar_WeapWrn1, "Ar_WeapWrn1"},
    {EActorSoundDefs::Ar_WeapWrn2, "Ar_WeapWrn2"},
    {EActorSoundDefs::Ar_Wrn1, "Ar_Wrn1"},
    {EActorSoundDefs::Ar_Wrn2, "Ar_Wrn2"},
    {EActorSoundDefs::Ar_Wrn3, "Ar_Wrn3"},
    {EActorSoundDefs::Ar_VictimAck, "Ar_VictimAck"},
    {EActorSoundDefs::Ar_Thief, "Ar_Thief"},
    {EActorSoundDefs::Ar_Rsp, "Ar_Rsp"},
    {EActorSoundDefs::Sniper_Ack, "Sniper_Ack"},
    {EActorSoundDefs::InCa_BackupCll, "InCa_BackupCll"},
    {EActorSoundDefs::InCa_ChckCvr, "InCa_ChckCvr"},
    {EActorSoundDefs::InCa_CivRptFail, "InCa_CivRptFail"},
    {EActorSoundDefs::InCa_CivUpset, "InCa_CivUpset"},
    {EActorSoundDefs::InCa_ClstTnt, "InCa_ClstTnt"},
    {EActorSoundDefs::InCa_HMTnt, "InCa_HMTnt"},
    {EActorSoundDefs::InCa_Idle, "InCa_Idle"},
    {EActorSoundDefs::InCa_NitiateHMKnwn, "InCa_NitiateHMKnwn"},
    {EActorSoundDefs::InCa_SrchLdr, "InCa_SrchLdr"},
    {EActorSoundDefs::InCa_Stnd, "InCa_Stnd"},
    {EActorSoundDefs::InCa_StndAgtd, "InCa_StndAgtd"},
    {EActorSoundDefs::InCa_StndAgtdLdr, "InCa_StndAgtdLdr"},
    {EActorSoundDefs::InCa_StndAgtdHMKnwn, "InCa_StndAgtdHMKnwn"},
    {EActorSoundDefs::InCa_StndAgtdHMKnwnLdr, "InCa_StndAgtdHMKnwnLdr"},
    {EActorSoundDefs::InCa_StndHMKnwn, "InCa_StndHMKnwn"},
    {EActorSoundDefs::InCa_StndHMKnwnLdr, "InCa_StndHMKnwnLdr"},
    {EActorSoundDefs::InCa_StndLdr, "InCa_StndLdr"},
    {EActorSoundDefs::InCa_StndRsp, "InCa_StndRsp"},
    {EActorSoundDefs::InCa_StndLckDwnFlsAlrm, "InCa_StndLckDwnFlsAlrm"},
    {EActorSoundDefs::InCa_VntTnt, "InCa_VntTnt"},
    {EActorSoundDefs::InCa_Brk2Civ, "InCa_Brk2Civ"},
    {EActorSoundDefs::InCa_Brk2Grd, "InCa_Brk2Grd"},
    {EActorSoundDefs::InCa_Brk2Rdo, "InCa_Brk2Rdo"},
    {EActorSoundDefs::InCa_BrkAsk, "InCa_BrkAsk"},
    {EActorSoundDefs::InCa_GhostAsk, "InCa_GhostAsk"},
    {EActorSoundDefs::InCa_TriggerTheAlarm, "InCa_TriggerTheAlarm"},
    {EActorSoundDefs::InCa_Xpln47Thief, "InCa_Xpln47Thief"},
    {EActorSoundDefs::InCa_DstrssInv, "InCa_DstrssInv"},
    {EActorSoundDefs::InCa_DstrssLdr, "InCa_DstrssLdr"},
    {EActorSoundDefs::InCa_DstrssInvLdr, "InCa_DstrssInvLdr"},
    {EActorSoundDefs::InCa_WakeAsk, "InCa_WakeAsk"},
    {EActorSoundDefs::InCa_47Rcall, "InCa_47Rcall"},
    {EActorSoundDefs::InCa_WakerStnd, "InCa_WakerStnd"},
    {EActorSoundDefs::InCa_ClsCmbtAck, "InCa_ClsCmbtAck"},
    {EActorSoundDefs::InCa_SeeDthInv, "InCa_SeeDthInv"},
    {EActorSoundDefs::InCa_SeeDthInvLdr, "InCa_SeeDthInvLdr"},
    {EActorSoundDefs::InCa_SeeDthLdr, "InCa_SeeDthLdr"},
    {EActorSoundDefs::InCa_XploInv, "InCa_XploInv"},
    {EActorSoundDefs::InCa_XploInvLdr, "InCa_XploInvLdr"},
    {EActorSoundDefs::InCa_XploLdr, "InCa_XploLdr"},
    {EActorSoundDefs::InCa_AlarmAck, "InCa_AlarmAck"},
    {EActorSoundDefs::InCa_GnShtInv, "InCa_GnShtInv"},
    {EActorSoundDefs::InCa_GnShtInvLdr, "InCa_GnShtInvLdr"},
    {EActorSoundDefs::InCa_GnShtLdr, "InCa_GnShtLdr"},
    {EActorSoundDefs::InCa_RecurSvrInv, "InCa_RecurSvrInv"},
    {EActorSoundDefs::InCa_RecurSvrInvLdr, "InCa_RecurSvrInvLdr"},
    {EActorSoundDefs::InCa_RecurSvrInvRsp, "InCa_RecurSvrInvRsp"},
    {EActorSoundDefs::InCa_RecurSvrLdr, "InCa_RecurSvrLdr"},
    {EActorSoundDefs::InCa_RecurSvrRsp, "InCa_RecurSvrRsp"},
    {EActorSoundDefs::InCa_LckDwnGtOutLdr, "InCa_LckDwnGtOutLdr"},
    {EActorSoundDefs::InCa_LckDwnGtOutRsp, "InCa_LckDwnGtOutRsp"},
    {EActorSoundDefs::InCa_LckDwnWrn1, "InCa_LckDwnWrn1"},
    {EActorSoundDefs::InCa_LckDwnWrn2, "InCa_LckDwnWrn2"},
    {EActorSoundDefs::InCa_LckDwnWrn3, "InCa_LckDwnWrn3"},
    {EActorSoundDefs::InCa_LckDwnCivCmnt, "InCa_LckDwnCivCmnt"},
    {EActorSoundDefs::InCa_FrskAck, "InCa_FrskAck"},
    {EActorSoundDefs::InCa_Frsk, "InCa_Frsk"},
    {EActorSoundDefs::InCa_FrskCln, "InCa_FrskCln"},
    {EActorSoundDefs::InCa_FrskWpn, "InCa_FrskWpn"},
    {EActorSoundDefs::InCa_Xpln47Wpn, "InCa_Xpln47Wpn"},
    {EActorSoundDefs::InCa_XplnAccdnt, "InCa_XplnAccdnt"},
    {EActorSoundDefs::InCa_XplnDedBdy, "InCa_XplnDedBdy"},
    {EActorSoundDefs::InCa_XplnDedBdyMassive, "InCa_XplnDedBdyMassive"},
    {EActorSoundDefs::InCa_XplnDrgBdy, "InCa_XplnDrgBdy"},
    {EActorSoundDefs::InCa_XplnDstrss, "InCa_XplnDstrss"},
    {EActorSoundDefs::InCa_XplnExplo, "InCa_XplnExplo"},
    {EActorSoundDefs::InCa_XplnGhost, "InCa_XplnGhost"},
    {EActorSoundDefs::InCa_XplnGnsht, "InCa_XplnGnsht"},
    {EActorSoundDefs::InCa_XplnNkdBdy, "InCa_XplnNkdBdy"},
    {EActorSoundDefs::InCa_XplnPcfdBdy, "InCa_XplnPcfdBdy"},
    {EActorSoundDefs::InCa_XplnSeeDth, "InCa_XplnSeeDth"},
    {EActorSoundDefs::InCa_XplnTrspss, "InCa_XplnTrspss"},
    {EActorSoundDefs::InCa_XplnX, "InCa_XplnX"},
    {EActorSoundDefs::InCa_XplnWpn, "InCa_XplnWpn"},
    {EActorSoundDefs::InCa_XplnDsg, "InCa_XplnDsg"},
    {EActorSoundDefs::InCa_XplnImposter, "InCa_XplnImposter"},
    {EActorSoundDefs::InCa_XplnRecurSvr, "InCa_XplnRecurSvr"},
    {EActorSoundDefs::InCa_XplnRsp, "InCa_XplnRsp"},
    {EActorSoundDefs::InCa_XplnAckRdo, "InCa_XplnAckRdo"},
    {EActorSoundDefs::InCa_XplnKnckDwn, "InCa_XplnKnckDwn"},
    {EActorSoundDefs::InCa_XplnKnckDwnVctm, "InCa_XplnKnckDwnVctm"},
    {EActorSoundDefs::InCa_XplnKnckDwnGhost, "InCa_XplnKnckDwnGhost"},
    {EActorSoundDefs::InCa_XplnSeeStrngl, "InCa_XplnSeeStrngl"},
    {EActorSoundDefs::InCa_XplnHuntTargetWin, "InCa_XplnHuntTargetWin"},
    {EActorSoundDefs::InCa_XplnHuntTargetFail, "InCa_XplnHuntTargetFail"},
    {EActorSoundDefs::InCa_VIPDownAck, "InCa_VIPDownAck"},
    {EActorSoundDefs::InCa_VIPKillAck, "InCa_VIPKillAck"},
    {EActorSoundDefs::Accdnt_Inv, "Accdnt_Inv"},
    {EActorSoundDefs::InDedBdy_BloodPllAck, "InDedBdy_BloodPllAck"},
    {EActorSoundDefs::InDedBdy_Ack, "InDedBdy_Ack"},
    {EActorSoundDefs::InDedBdy_NkdAck, "InDedBdy_NkdAck"},
    {EActorSoundDefs::InDedBdy_Inv, "InDedBdy_Inv"},
    {EActorSoundDefs::InDedBdy_BllPllRpt, "InDedBdy_BllPllRpt"},
    {EActorSoundDefs::InDedBdy_Massive, "InDedBdy_Massive"},
    {EActorSoundDefs::InDedBdy_PcfdInv, "InDedBdy_PcfdInv"},
    {EActorSoundDefs::InDedBdy_CntnAck, "InDedBdy_CntnAck"},
    {EActorSoundDefs::InDedBdy_Stnd, "InDedBdy_Stnd"},
    {EActorSoundDefs::InDedBdy_CircleBdy, "InDedBdy_CircleBdy"},
    {EActorSoundDefs::InDedBdy_CivCmnt, "InDedBdy_CivCmnt"},
    {EActorSoundDefs::InDedBdy_PrmtrBrchWrn1, "InDedBdy_PrmtrBrchWrn1"},
    {EActorSoundDefs::InDedBdy_PrmtrBrchWrn2, "InDedBdy_PrmtrBrchWrn2"},
    {EActorSoundDefs::InDedBdy_47AsGrdAck, "InDedBdy_47AsGrdAck"},
    {EActorSoundDefs::InDedBdy_BodyGone, "InDedBdy_BodyGone"},
    {EActorSoundDefs::InDedBdy_VctmRcvr, "InDedBdy_VctmRcvr"},
    {EActorSoundDefs::InDedBdy_WakerWake, "InDedBdy_WakerWake"},
    {EActorSoundDefs::InDedBdy_WakeRsp, "InDedBdy_WakeRsp"},
    {EActorSoundDefs::InDedBdy_WakeNkdLdr, "InDedBdy_WakeNkdLdr"},
    {EActorSoundDefs::InDedBdy_WakeNkdRsp, "InDedBdy_WakeNkdRsp"},
    {EActorSoundDefs::Rcvr_Xpln47, "Rcvr_Xpln47"},
    {EActorSoundDefs::Rcvr_XplnDsg, "Rcvr_XplnDsg"},
    {EActorSoundDefs::Rcvr_XplnKnckDwn, "Rcvr_XplnKnckDwn"},
    {EActorSoundDefs::InDsg_FllwWrn1, "InDsg_FllwWrn1"},
    {EActorSoundDefs::InDsg_FllwWrn2, "InDsg_FllwWrn2"},
    {EActorSoundDefs::InDsg_FllwWrn3, "InDsg_FllwWrn3"},
    {EActorSoundDefs::InDsg_Pzzl, "InDsg_Pzzl"},
    {EActorSoundDefs::InDsg_Stnd, "InDsg_Stnd"},
    {EActorSoundDefs::InDsg_StndDistance, "InDsg_StndDistance"},
    {EActorSoundDefs::InDsg_StndHidden, "InDsg_StndHidden"},
    {EActorSoundDefs::InDsg_HdNPlnSght, "InDsg_HdNPlnSght"},
    {EActorSoundDefs::InDsg_FllwWrn1Ack, "InDsg_FllwWrn1Ack"},
    {EActorSoundDefs::InDsg_FllwWrn1BadAction, "InDsg_FllwWrn1BadAction"},
    {EActorSoundDefs::InDsg_FllwWrn1Wpn, "InDsg_FllwWrn1Wpn"},
    {EActorSoundDefs::InDsg_FllwWrn1BadSound, "InDsg_FllwWrn1BadSound"},
    {EActorSoundDefs::InDsg_FllwWrnJoinr, "InDsg_FllwWrnJoinr"},
    {EActorSoundDefs::InDsg_FllwWrn1ShadyItem, "InDsg_FllwWrn1ShadyItem"},
    {EActorSoundDefs::Trspss_Stnd, "Trspss_Stnd"},
    {EActorSoundDefs::Trspss_Wrn1, "Trspss_Wrn1"},
    {EActorSoundDefs::Trspss_Wrn2, "Trspss_Wrn2"},
    {EActorSoundDefs::Trspss_Wrn3, "Trspss_Wrn3"},
    {EActorSoundDefs::Trspss_Rsp, "Trspss_Rsp"},
    {EActorSoundDefs::Trspss_SrchAckLegal47, "Trspss_SrchAckLegal47"},
    {EActorSoundDefs::Trspss_EscortAck, "Trspss_EscortAck"},
    {EActorSoundDefs::Trspss_EscortRequest, "Trspss_EscortRequest"},
    {EActorSoundDefs::Trspss_EscortRequestRepeat, "Trspss_EscortRequestRepeat"},
    {EActorSoundDefs::Trspss_EscortStayClose, "Trspss_EscortStayClose"},
    {EActorSoundDefs::Trspss_EscortOk, "Trspss_EscortOk"},
    {EActorSoundDefs::Trspss_EscortStnd, "Trspss_EscortStnd"},
    {EActorSoundDefs::Trspss_EscortArrest, "Trspss_EscortArrest"},
    {EActorSoundDefs::Trspss_EscortExit, "Trspss_EscortExit"},
    {EActorSoundDefs::Trspss_EscortStayRequest, "Trspss_EscortStayRequest"},
    {EActorSoundDefs::InCu_Brk2Rdo, "InCu_Brk2Rdo"},
    {EActorSoundDefs::InCu_CivCmnd, "InCu_CivCmnd"},
    {EActorSoundDefs::InCu_Stnd, "InCu_Stnd"},
    {EActorSoundDefs::InCu_CivRsp, "InCu_CivRsp"},
    {EActorSoundDefs::InCu_BackupRqst, "InCu_BackupRqst"},
    {EActorSoundDefs::InCu_CrAlrmAck, "InCu_CrAlrmAck"},
    {EActorSoundDefs::InCu_CrAlrmLdr, "InCu_CrAlrmLdr"},
    {EActorSoundDefs::InCu_CrAlrmStndRsp, "InCu_CrAlrmStndRsp"},
    {EActorSoundDefs::InCu_FtStpsAck, "InCu_FtStpsAck"},
    {EActorSoundDefs::InCu_FtStpsStnd, "InCu_FtStpsStnd"},
    {EActorSoundDefs::InCu_PrpTssHearAck, "InCu_PrpTssHearAck"},
    {EActorSoundDefs::InCu_PrpTssHearInv, "InCu_PrpTssHearInv"},
    {EActorSoundDefs::InCu_PrpTssHearLdr, "InCu_PrpTssHearLdr"},
    {EActorSoundDefs::InCu_PrpTssHearStndRsp, "InCu_PrpTssHearStndRsp"},
    {EActorSoundDefs::InCu_PrpTssSeeAck, "InCu_PrpTssSeeAck"},
    {EActorSoundDefs::InCu_PrpTssSeeInv, "InCu_PrpTssSeeInv"},
    {EActorSoundDefs::InCu_PrpTssSeeLdr, "InCu_PrpTssSeeLdr"},
    {EActorSoundDefs::InCu_PrpTssSeeStndRsp, "InCu_PrpTssSeeStndRsp"},
    {EActorSoundDefs::InCu_RdoAck, "InCu_RdoAck"},
    {EActorSoundDefs::InCu_RdoInv, "InCu_RdoInv"},
    {EActorSoundDefs::InCu_RdoLdr, "InCu_RdoLdr"},
    {EActorSoundDefs::InCu_RdoStndRsp, "InCu_RdoStndRsp"},
    {EActorSoundDefs::InCu_WpnInv, "InCu_WpnInv"},
    {EActorSoundDefs::InCu_RecurAck, "InCu_RecurAck"},
    {EActorSoundDefs::InCu_RecurInv, "InCu_RecurInv"},
    {EActorSoundDefs::InCu_RecurLdr, "InCu_RecurLdr"},
    {EActorSoundDefs::InCu_RecurRsp, "InCu_RecurRsp"},
    {EActorSoundDefs::InCu_ItemAckLdr, "InCu_ItemAckLdr"},
    {EActorSoundDefs::InCu_CrAlrmStndStndRsp, "InCu_CrAlrmStndStndRsp"},
    {EActorSoundDefs::InCu_EscrtTrgtRedLight, "InCu_EscrtTrgtRedLight"},
    {EActorSoundDefs::InCu_EscrtTrgtGreenLight, "InCu_EscrtTrgtGreenLight"},
    {EActorSoundDefs::InSt_HMAglty, "InSt_HMAglty"},
    {EActorSoundDefs::InSt_HMBz, "InSt_HMBz"},
    {EActorSoundDefs::InSt_HMBzStnd, "InSt_HMBzStnd"},
    {EActorSoundDefs::InSt_HMEntXit, "InSt_HMEntXit"},
    {EActorSoundDefs::InSt_HMInCvr, "InSt_HMInCvr"},
    {EActorSoundDefs::InSt_HMSnkng, "InSt_HMSnkng"},
    {EActorSoundDefs::InSt_PrpTssSee, "InSt_PrpTssSee"},
    {EActorSoundDefs::InSt_Stnd, "InSt_Stnd"},
    {EActorSoundDefs::InSt_Wrn, "InSt_Wrn"},
    {EActorSoundDefs::InSt_HM2Cls, "InSt_HM2Cls"},
    {EActorSoundDefs::InSt_SickAck, "InSt_SickAck"},
    {EActorSoundDefs::InSt_AdiosRequest, "InSt_AdiosRequest"},
    {EActorSoundDefs::InSt_PQ, "InSt_PQ"},
    {EActorSoundDefs::FseBx_Fixed, "FseBx_Fixed"},
    {EActorSoundDefs::FseBx_Fixing, "FseBx_Fixing"},
    {EActorSoundDefs::FseBx_GoFix, "FseBx_GoFix"},
    {EActorSoundDefs::FseBx_SabAck, "FseBx_SabAck"},
    {EActorSoundDefs::Sentry_DenyEntry, "Sentry_DenyEntry"},
    {EActorSoundDefs::Sentry_Frsk, "Sentry_Frsk"},
    {EActorSoundDefs::Sentry_FrskRequest, "Sentry_FrskRequest"},
    {EActorSoundDefs::Sentry_ItemRequest, "Sentry_ItemRequest"},
    {EActorSoundDefs::Sentry_Accepted, "Sentry_Accepted"},
    {EActorSoundDefs::Sentry_FrskWpnAck, "Sentry_FrskWpnAck"},
    {EActorSoundDefs::Sentry_47LoiterAck, "Sentry_47LoiterAck"},
    {EActorSoundDefs::Sentry_DenyDsg, "Sentry_DenyDsg"},
    {EActorSoundDefs::Sentry_PostCommentLdr, "Sentry_PostCommentLdr"},
    {EActorSoundDefs::Sentry_PostCommentRsp, "Sentry_PostCommentRsp"},
    {EActorSoundDefs::VIP_MssgnA_Ldr, "VIP_MssgnA_Ldr"},
    {EActorSoundDefs::VIP_MssgnB_Rsp, "VIP_MssgnB_Rsp"},
    {EActorSoundDefs::VIP_MssgnC_Ldr, "VIP_MssgnC_Ldr"},
    {EActorSoundDefs::VIP_MssgnD_Rsp, "VIP_MssgnD_Rsp"},
    {EActorSoundDefs::VIP_MssngCallOut, "VIP_MssngCallOut"},
    {EActorSoundDefs::Dth_Sick, "Dth_Sick"},
    {EActorSoundDefs::Dth_Poison, "Dth_Poison"},
    {EActorSoundDefs::Gen_Avoid, "Gen_Avoid"},
    {EActorSoundDefs::Gen_CloseCall, "Gen_CloseCall"},
    {EActorSoundDefs::Gen_PhnPckUP, "Gen_PhnPckUP"},
    {EActorSoundDefs::Gen_PhoneActLockdown, "Gen_PhoneActLockdown"},
    {EActorSoundDefs::Cmbt_FlushOutLdr, "Cmbt_FlushOutLdr"},
    {EActorSoundDefs::Cmbt_HMPrptssKnckOut, "Cmbt_HMPrptssKnckOut"},
    {EActorSoundDefs::InCa_FrskHeadsUpLdr, "InCa_FrskHeadsUpLdr"},
    {EActorSoundDefs::InCa_FrskHeadsUpRdo, "InCa_FrskHeadsUpRdo"},
    {EActorSoundDefs::InCa_XplnLOS, "InCa_XplnLOS"},
    {EActorSoundDefs::InCa_XplnGotShot, "InCa_XplnGotShot"},
    {EActorSoundDefs::InDedBdy_CivCmntPhone, "InDedBdy_CivCmntPhone"},
    {EActorSoundDefs::InDedBdy_NoFaulVctmXpln, "InDedBdy_NoFaulVctmXpln"},
    {EActorSoundDefs::InDsg_FllwWrn1Nkd, "InDsg_FllwWrn1Nkd"},
    {EActorSoundDefs::Ar_BlameKnckDwnMelee, "Ar_BlameKnckDwnMelee"},
    {EActorSoundDefs::Exp_Carry, "Exp_Carry"},
    {EActorSoundDefs::Exp_ClearThroat, "Exp_ClearThroat"},
    {EActorSoundDefs::Exp_Cough, "Exp_Cough"},
    {EActorSoundDefs::Exp_Drink, "Exp_Drink"},
    {EActorSoundDefs::Exp_Exhale, "Exp_Exhale"},
    {EActorSoundDefs::Exp_Idle, "Exp_Idle"},
    {EActorSoundDefs::Exp_Inhale, "Exp_Inhale"},
    {EActorSoundDefs::Exp_InhaleFast, "Exp_InhaleFast"},
    {EActorSoundDefs::Exp_Sniff, "Exp_Sniff"},
    {EActorSoundDefs::Exp_Swallow, "Exp_Swallow"},
    {EActorSoundDefs::Exp_Think, "Exp_Think"},
    {EActorSoundDefs::Exp_Scared, "Exp_Scared"},
    {EActorSoundDefs::Exp_Gld, "Exp_Gld"},
    {EActorSoundDefs::Exp_Dsppntd, "Exp_Dsppntd"},
    {EActorSoundDefs::Exp_InPain, "Exp_InPain"},
    {EActorSoundDefs::InCa_AckBdy, "InCa_AckBdy"},
    {EActorSoundDefs::InCa_AckBdyLdr, "InCa_AckBdyLdr"},
    {EActorSoundDefs::InDedBdy_CivCmntPcfd, "InDedBdy_CivCmntPcfd"},
    {EActorSoundDefs::InDedBdy_CivCmntPhonePcfd, "InDedBdy_CivCmntPhonePcfd"},
    {EActorSoundDefs::Gen_SocialAck, "Gen_SocialAck"}
};

// list of all EGestureCategory values and their string names
static const std::map<EGestureCategory, std::string> g_mGestureCategories = {
    {EGestureCategory::EGC_None, "EGC_None"},
    {EGestureCategory::EGC_AmbientDialog, "EGC_AmbientDialog"},
    {EGestureCategory::EGC_TrespassWarn1, "EGC_TrespassWarn1"},
    {EGestureCategory::EGC_TrespassWarn2, "EGC_TrespassWarn2"},
    {EGestureCategory::EGC_TrespassWarn3, "EGC_TrespassWarn3"},
    {EGestureCategory::EGC_StopWarn, "EGC_StopWarn"}
};

void ZActorUtilsDbgEffect::DrawUIForSpeakEntity()
{
    ImGui::PushID("##speak_entity");

    if (ImGui::CollapsingHeader("SpeakEntity"))
    {
        auto s_SpeakBinding = GetSpeakEntityBinding(m_rTargetActor);

        const auto s_eSoundDef = s_SpeakBinding.m_eSoundDef.value_or(EActorSoundDefs::_NoSound);
        if (ImGui::BeginCombo("SoundDef", g_mSoundDefs.at(s_eSoundDef).c_str()))
        {
            for (auto [s_eDef, s_sName] : g_mSoundDefs)
            {
                if (ImGui::Selectable(
                        s_sName.c_str(),
                        s_eDef == s_eSoundDef
                    ))
                {
                    s_SpeakBinding.m_eSoundDef = s_eDef;
                    s_SpeakBinding.Start();
                }
            }

            ImGui::EndCombo();
        }

        const auto s_eGestureCategory = s_SpeakBinding.m_eGesture.value_or(EGestureCategory::EGC_None);
        if (ImGui::BeginCombo("Gesture Category", g_mGestureCategories.at(s_eGestureCategory).c_str()))
        {
            for (auto [s_eCat, s_sName] : g_mGestureCategories)
            {
                if (ImGui::Selectable(
                        s_sName.c_str(),
                        s_eCat == s_eGestureCategory
                    ))
                {
                    s_SpeakBinding.m_eGesture = s_eCat;
                    s_SpeakBinding.Start();
                }
            }

            ImGui::EndCombo();
        }

        auto s_bAllowInterrupt = s_SpeakBinding.m_bAllowInterrupt.value_or(false);
        if (ImGui::Checkbox("Allow Interrupt", &s_bAllowInterrupt))
        {
            s_SpeakBinding.m_bAllowInterrupt = s_bAllowInterrupt;
        }

        if (ImGui::Button("Start"))
        {
            s_SpeakBinding.Start();
        }

        if (ImGui::Button("Stop"))
        {
            s_SpeakBinding.Stop();
        }

        ImGui::BeginDisabled();
        auto s_bIsSpeaking = s_SpeakBinding.IsSpeaking();
        ImGui::Checkbox("Is Speaking", &s_bIsSpeaking);
        ImGui::EndDisabled();
    }

    ImGui::PopID();
}
#pragma endregion

REGISTER_CHAOS_EFFECT(ZActorUtilsDbgEffect);

#endif // _DEBUG
