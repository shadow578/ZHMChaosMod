#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

class ZResourceProvider;

class ZWickermanEffect : public ZActorUtilsEffectBase
{
  public:
    void LoadResources() override;
    void OnClearScene() override;
    bool Available() const override;

    void OnDrawDebugUI() override;

    void Start() override
    {
        m_bActive = true;
    }
    void Stop() override
    {
        m_bActive = false;
    }

    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

    EDuration GetDuration() const override
    {
        return EDuration::Short;
    }

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Wickerman";
    }

  private:
    std::unique_ptr<ZResourceProvider> m_pDeathAnimBurnResource;
    bool m_bActive = false;
    float m_fRadius = 15.f;
};
