#pragma once
#include <Glacier/ZEntity.h>
#include <Glacier/ZResource.h>

#include <functional>
#include <string>

namespace Utils
{
    /**
     * Cast data without checks or conversions.
     */
    template <typename T>
    static T* CastRaw(void* p_pData)
    {
        return reinterpret_cast<T*>(p_pData);
    }

    /**
     * Check if a pointer is a instance of a class.
     * @template Base Class to check if instance of.
     * @template T input type
     * @param p_pObj Object pointer to check.
     */
    template <typename Base, typename T>
    static bool IsInstanceOf(const T* p_pObj)
    {
        return dynamic_cast<const Base*>(p_pObj) != nullptr;
    }

    /**
     * Copy a string to the system clipboard.
     * @param p_sData Data to copy.
     */
    void CopyToClipboard(const std::string& p_sData);

    /**
     * Open a URL in the default browser
     */
    void OpenBrowser(const std::string& p_sUrl);

    /**
     * Get a timestamp in seconds.
     * the timestamp is guranteed to be monotonic increasing, but may not represent wall-clock time.
     */
    uint64_t GetTimestamp();

    /**
     * Convert a string to lowercase, without modifying the input string.
     */
    std::string ToLower(const std::string& p_sInput);

    /**
     * Heuristic check if a pointer can be considered reasonable, checking
     * for common failure cases observed in the engine.
     * If this function returns false, the pointer is likely invalid and should not be dereferenced.
     * TL;DR: this is basically a fancy nullptr check.
     *
     * @param p_pPtr Pointer to check.
     */
    bool IsReasonablePointer(const void* p_pPtr);

    /**
     * Release the reference held by a resource pointer (if any) and reset it to an empty pointer.
     *
     * Use this instead of `ptr = {}`: ZResourcePtr has no copy assignment operator, so assigning
     * just overwrites the resource index and leaks the reference that was held before.
     * That might cause a game crash if the chunk containing the resource is unmounted.
     */
    void ReleaseResourcePtr(ZResourcePtr& p_rResourcePtr);
}; // namespace Utils

// std::hash and std::equal_to specializations for TEntityRef<T>, as the SDK lacks them.
// this allows using TEntityRef<T> as a key in unordered containers like std::unordered_set.
template <typename T>
struct std::hash<TEntityRef<T>>
{
    size_t operator()(const TEntityRef<T>& p_rEnt) const noexcept
    {
        return std::hash<ZEntityRef>{}(p_rEnt.m_entityRef);
    }
};

template <typename T>
struct std::equal_to<TEntityRef<T>>
{
    bool operator()(
        const TEntityRef<T>& p_rEntA,
        const TEntityRef<T>& p_rEntB
    ) const noexcept
    {
        return p_rEntA.m_entityRef == p_rEntB.m_entityRef;
    }
};
