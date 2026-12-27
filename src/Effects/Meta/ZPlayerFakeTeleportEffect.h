#pragma once
#include "Effects/Base/ZWrapperEffectBase.h"

#include <Glacier/ZMath.h>

class ZPlayerFakeTeleportEffect : public ZWrapperEffectBase
{
  public:
    ZPlayerFakeTeleportEffect(std::unique_ptr<IChaosEffect> p_pWrapped)
        : ZWrapperEffectBase(std::move(p_pWrapped))
    {
    }

    void OnDrawDebugUI() override;
    bool IsCompatibleWith(const IChaosEffect* p_pOther) const override;

    void Start() override;
    void Stop() override;

    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

    std::string GetName() const override;
    std::string GetDisplayName(const bool p_bVoting) const override;

    void LoadConfiguration(const ZConfigurationAccessor* p_pConfiguration) override;
    void DrawConfigUI(ZConfigurationAccessor* p_pConfiguration) override;

  private:
    float32 m_fWaitTime = 10.f;
    bool m_bInFakeTeleport = false;
    float32 m_fElapsedTime = 0.f;
    SMatrix m_mOriginalTrans{};
};
