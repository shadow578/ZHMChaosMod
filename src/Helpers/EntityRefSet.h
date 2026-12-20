#pragma once

#include <Glacier/ZEntity.h>

#include <functional>
#include <unordered_set>

template <typename T>
struct TEntityRefHash
{
    std::size_t operator()(const TEntityRef<T>& p_rEnt) const
    {
        return std::hash<ZEntityRef>{}(p_rEnt.m_entityRef);
    }
};

template <typename T>
struct TEntityRefEqual
{
    bool operator()(
        const TEntityRef<T>& p_rEntA,
        const TEntityRef<T>& p_rEntB
    ) const
    {
        return p_rEntA.m_entityRef == p_rEntB.m_entityRef;
    }
};

template <typename T>
using TEntityRefSet = std::unordered_set<
    TEntityRef<T>,
    TEntityRefHash<T>,
    TEntityRefEqual<T>>;
