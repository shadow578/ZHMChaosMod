#pragma once
#include "IChaosEffect.h"
#include "Entity/Bindings/SFXLogicShotActivateEntityBinding.h"

#include <vector>

class ZTriggerFXShotActivateEffect : public IChaosEffect
{
  public:
    void OnEnterScene(const std::string_view& p_sScene) override;
    void OnClearScene() override;
    bool Available() const override;

    void OnDrawDebugUI() override;

    void Start() override;

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Everything Breaks";
    }

    EDuration GetDuration() const override
    {
        return EDuration::OneShot;
    }

  private:
    float32 m_fMaxDistance = 50.f;
    std::vector<SFXLogicShotActivateEntityBinding> m_aShotActivateEntities;
};
