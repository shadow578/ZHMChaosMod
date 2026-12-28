#include "IChaosEffect.h"

#include <memory>

/**
 * Wraps another effect via a pointer and forwards all calls to it.
 * A class that inherits from this can add pre- and post-processing
 * logic as well as override specific methods to change the behavior of the wrapped effect.
 * NOTE: Changes to IChaosEffect must be reflected in this class as well!
 */
class ZWrapperEffectBase : public virtual IChaosEffect
{
  protected:
    ZWrapperEffectBase(std::unique_ptr<IChaosEffect> p_pWrapped)
        : m_pWrapped(std::move(p_pWrapped))
    {
    }

    std::unique_ptr<IChaosEffect> m_pWrapped;

  public: // IChaosEffect
#define METHOD_FORWARD(RETURN_TYPE, NAME, ARGS, PARAMS, SPEC) \
    RETURN_TYPE NAME ARGS SPEC override                       \
    {                                                         \
        IChaosEffect::NAME PARAMS;                            \
        return m_pWrapped->NAME PARAMS;                       \
    }
#define SIMPLE_FORWARD(RETURN_TYPE, NAME) METHOD_FORWARD(RETURN_TYPE, NAME, (), (), )
#define SIMPLE_FORWARD_CONST(RETURN_TYPE, NAME) METHOD_FORWARD(RETURN_TYPE, NAME, (), (), const)

    SIMPLE_FORWARD(void, OnModInitialized);
    SIMPLE_FORWARD(void, OnModUnload);
    SIMPLE_FORWARD(void, OnEngineInitialized);
    METHOD_FORWARD(void, OnEnterScene, (const std::string_view& p_sScene), (p_sScene), )
    SIMPLE_FORWARD(void, OnClearScene);
    SIMPLE_FORWARD(void, LoadResources);

    METHOD_FORWARD(void, OnFrameUpdate, (const SGameUpdateEvent& p_UpdateEvent, const float32 p_fEffectTimeRemaining), (p_UpdateEvent, p_fEffectTimeRemaining), );
    METHOD_FORWARD(void, OnSlowUpdate, (const float32 p_fDeltaTime, const float32 p_fEffectTimeRemaining), (p_fDeltaTime, p_fEffectTimeRemaining), );
    METHOD_FORWARD(void, OnDrawUI, (const bool p_HasFocus), (p_HasFocus), );
    SIMPLE_FORWARD(void, OnDrawDebugUI);

    void Start() override
    {
        m_pWrapped->Start();
    }

    SIMPLE_FORWARD(void, Stop);

    SIMPLE_FORWARD_CONST(bool, Available);
    METHOD_FORWARD(bool, IsCompatibleWith, (const IChaosEffect* p_pOther), (p_pOther), const);
    SIMPLE_FORWARD_CONST(std::string, GetName);
    METHOD_FORWARD(std::string, GetDisplayName, (const bool p_bVoting), (p_bVoting), const);
    SIMPLE_FORWARD_CONST(EDuration, GetDuration);
    SIMPLE_FORWARD_CONST(std::set<std::string>, GetAttribution);

    METHOD_FORWARD(void, LoadConfiguration, (const ZConfigurationAccessor* p_pConfiguration), (p_pConfiguration), );
    METHOD_FORWARD(void, DrawConfigUI, (ZConfigurationAccessor * p_pConfiguration), (p_pConfiguration), );
    SIMPLE_FORWARD_CONST(bool, IsEnabled);

#undef SIMPLE_FORWARD
#undef SIMPLE_FORWARD_CONST
#undef METHOD_FORWARD
};
