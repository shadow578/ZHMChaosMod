#pragma once
#include "Effects/Base/Companion/ZActorUtilsEffectBase.h"

#include "Helpers/Utils.h"

#include <unordered_set>

class ZActor;

class ZPacifyForcefieldEffect : public ZActorUtilsEffectBase
{
  public:
    void OnDrawDebugUI() override;

    void Start() override;
    void Stop() override;
    void OnSlowUpdate(const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining) override;

    EDuration GetDuration() const override
    {
        return EDuration::Short;
    }

    std::string GetDisplayName(const bool p_bVoting) const override
    {
        return "Forcefield";
    }

  private:
    bool m_bActive = false;
    float32 m_fRadius = 10.f;
    float32 m_fImpulseStrengthMax = 450.f; // scales by distance from player, so has to be quite high.
    std::unordered_set<TEntityRef<ZActor>> m_sPacifiedActors;

    void PacifyAndTrackActor(const TEntityRef<ZActor>& p_rActor);
    void ReviveAndUntrackActor(const TEntityRef<ZActor>& p_rActor);
    bool ActorIsPacifiedByUs(const TEntityRef<ZActor>& p_rActor) const;
};
