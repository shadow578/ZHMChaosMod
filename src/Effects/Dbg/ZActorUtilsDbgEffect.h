#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include <Glacier/ZEntity.h>

#include <vector>

class ZResourceProvider;
class ZActor;

/**
 * Debug Effect for testing Actor Utils functionality.
 */
class ZActorUtilsDbgEffect final : public ZActorUtilsEffectBase
{
  public:
    void LoadResources() override;
    void OnClearScene() override;
    void Start() override {}

    void OnDrawDebugUI() override;

    bool IsEnabled() const override
    {
        return false;
    }

  private:
    TEntityRef<ZActor> m_rTargetActor;

  private: // ActorUtils.h
    void DrawUIForSDKActorUtils();

  private: // ActorAIPerceptibilityDisabled
    void DrawUIForActorAIPerceptibilityDisabled();

  private: // ActorPickerEffectDrama
    std::vector<std::unique_ptr<ZResourceProvider>> m_apEffectDramaResources;

    void LoadResourcesForActorPickerEffectDrama();
    void ClearSceneForActorPickerEffectDrama();
    void DrawUIForActorPickerEffectDrama();

  private: // ActorProxy
    void DrawUIForActorProxy();

  private: // AIGoal
    void DrawUIForAIGoal();

  private: // AIModifier
    void DrawUIForAIModifier();

  private: // RagdollAttacher
    void DrawUIForRagdollAttacher();

  private: // SpeakEntity
    void DrawUIForSpeakEntity();
};