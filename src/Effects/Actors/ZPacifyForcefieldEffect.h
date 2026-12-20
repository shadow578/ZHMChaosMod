#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include <vector>

class ZActor;

class ZPacifyForcefieldEffect : public ZActorUtilsEffectBase
{
  public:
    void OnDrawDebugUI() override;

    void Start() override;

    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

  private:
    std::vector<TEntityRef<ZActor>> m_aTargets;
    float32 m_fRadius = 10.f;
    float32 m_fImpulseStrength = 5.f;
};
