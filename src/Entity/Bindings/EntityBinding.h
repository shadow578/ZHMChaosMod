/**
 * Helper Macros to define bindings around ZEntityRef.
 * Example usage:
 *
 * struct SMyEntityBinding
 * {
 *   BINDING_CONSTRUCTOR(SMyEntityBinding);
 *
 *   PROPERTY(int32, m_nSomeIntProperty);
 *   PROPERTY(float32, m_fSomeFloatProperty);
 *
 *   INPUT_PIN(SomeInputPin);
 *   OUTPUT_PIN(SomeOutputPin);
 * };
 *
 * This allows accessing properties and signaling pins like:
 * SMyEntityBinding s_Binding(s_rEntity);
 * auto s_nValue = s_Binding.m_nSomeIntProperty;
 * s_Binding.SomeInputPin();
 * s_Binding.SomeOutputPin_Out();
 */
#pragma once
#include <Glacier/ZEntity.h>

#include "Helpers/EntityUtils.h"

#include <optional>

/**
 * Base for all entity bindings.
 * Access the bound entity using the m_rEntity member.
 */
struct SEntityBinding
{
    ZEntityRef m_rEntity;
    SEntityBinding(ZEntityRef p_rEntity = {}) : m_rEntity(p_rEntity) {}

    operator bool() const
    {
        return m_rEntity && Utils::IsReasonableEntityRef(m_rEntity);
    }
};

// intellisense struggles with the PROPERTY macros, so simplify them
// for intellisense pass.
#ifdef __INTELLISENSE__

#define PROPERTY(TYPE, NAME) \
    std::optional<TYPE> NAME;

#define PROPERTY_RO(TYPE, NAME) \
    const std::optional<TYPE> NAME;

#define MEMBER_BINDING(BINDING_TYPE, BINDING_NAME, BOUND_MEMBER) \
    BINDING_TYPE BINDING_NAME;

#else // !__INTELLISENSE__

#define PROPERTY(TYPE, NAME)                               \
    inline std::optional<TYPE> __##NAME##_Get() const      \
    {                                                      \
        return Utils::GetProperty<TYPE>(m_rEntity, #NAME); \
    }                                                      \
    inline void __##NAME##_Set(const TYPE& value)          \
    {                                                      \
        Utils::SetProperty<TYPE>(m_rEntity, #NAME, value); \
    }                                                      \
    __declspec(property(get = __##NAME##_Get, put = __##NAME##_Set)) std::optional<TYPE> NAME;

#define PROPERTY_RO(TYPE, NAME)                            \
    inline std::optional<TYPE> __##NAME##_Get() const      \
    {                                                      \
        return Utils::GetProperty<TYPE>(m_rEntity, #NAME); \
    }                                                      \
    __declspec(property(get = __##NAME##_Get)) std::optional<TYPE> NAME;

#define MEMBER_BINDING(BINDING_TYPE, BINDING_NAME, BOUND_MEMBER)      \
    inline BINDING_TYPE __##BINDING_NAME##_Get() const                \
    {                                                                 \
        if (auto s_rBoundOpt = BOUND_MEMBER; s_rBoundOpt.has_value()) \
        {                                                             \
            return BINDING_TYPE(s_rBoundOpt.value());                 \
        }                                                             \
        return {};                                                    \
    }                                                                 \
    __declspec(property(get = __##BINDING_NAME##_Get)) BINDING_TYPE BINDING_NAME;

#endif // __INTELLISENSE__

#define INPUT_PIN(NAME)                  \
    inline void NAME()                   \
    {                                    \
        m_rEntity.SignalInputPin(#NAME); \
    }

#define INPUT_PIN_PARAM(NAME, TYPE)                                       \
    inline void NAME(const TYPE p_Param)                                  \
    {                                                                     \
        m_rEntity.SignalInputPin(#NAME, ZObjectRef::From<TYPE>(p_Param)); \
    }

#define OUTPUT_PIN(NAME)                  \
    inline void Out_##NAME()              \
    {                                     \
        m_rEntity.SignalOutputPin(#NAME); \
    }

#define OUTPUT_PIN_PARAM(NAME, TYPE)                                       \
    inline void Out_##NAME(const TYPE p_Param)                             \
    {                                                                      \
        m_rEntity.SignalOutputPin(#NAME, ZObjectRef::From<TYPE>(p_Param)); \
    }

#define EXPOSED_INTERFACE(INTERFACE, NAME)           \
    inline TEntityRef<INTERFACE> Query##NAME() const \
    {                                                \
        return TEntityRef<INTERFACE>(m_rEntity);     \
    }

#define SUBENTITY_BINDING(BINDING_TYPE, NAME, SUBENTITY_ID)                \
    inline BINDING_TYPE Get##NAME() const                                  \
    {                                                                      \
        return BINDING_TYPE(Utils::GetSubEntity(m_rEntity, SUBENTITY_ID)); \
    }
