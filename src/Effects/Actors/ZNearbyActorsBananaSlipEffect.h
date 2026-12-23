#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

class ZResourceProvider;

class ZNearbyActorsBananaSlipEffect : public ZActorUtilsEffectBase
{
  public:
    void LoadResources() override;
    void OnClearScene() override;
    bool Available() const override;

    void OnDrawDebugUI() override;

    bool IsCompatibleWith(const IChaosEffect* p_pOtherEffect) const override;

    void Start() override;

    EDuration GetDuration() const override
    {
        return EDuration::OneShot;
    }

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Clumsy Actors";
    }

  private:
    std::unique_ptr<ZResourceProvider> m_pBananaSlipAnimResource;
    float m_fRadius = 15.f;
};
