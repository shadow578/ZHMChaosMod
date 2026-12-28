#include "ZResourceProvider.h"

#include <Globals.h>
#include <Functions.h>
#include <Logging.h>

#define TAG "[ZResourceProvider] "

// apply some hacks to work around Glacier crashing on ANY inconvenience
// with resource handling.
// FIXME: maybe someday, we can remove this. not now though...
#define WORKAROUND_STUPID_GLACIER_RESOURCE_HANDLING 1

static std::string ResourceStatusToString(const EResourceStatus p_eStatus)
{
    switch (p_eStatus)
    {
    case RESOURCE_STATUS_UNKNOWN:
        return "UNKNOWN";
    case RESOURCE_STATUS_LOADING:
        return "LOADING";
    case RESOURCE_STATUS_INSTALLING:
        return "INSTALLING";
    case RESOURCE_STATUS_FAILED:
        return "FAILED";
    case RESOURCE_STATUS_VALID:
        return "VALID";
    default:
        return fmt::format("OTHER({})", static_cast<int>(p_eStatus));
    }
}

ZResourceProvider::ZResourceProvider(const std::string p_sResourcePath, const ZRuntimeResourceID p_ResourceId) : m_sResourcePath(p_sResourcePath),
                                                                                                                 m_ResourceID(p_ResourceId)
{
    if (!LoadResource(m_ResourcePtr))
    {
        Logger::Warn(TAG "Failed to load resource '{}' ({:016X}).", m_sResourcePath, m_ResourceID.GetID());
    }
}

ZResourceProvider::~ZResourceProvider()
{
    // m_ResourcePtr will be automatically released
}

bool ZResourceProvider::IsAvailable() const
{
    if (!m_ResourcePtr)
    {
        return false;
    }

    const auto& s_Info = m_ResourcePtr.GetResourceInfo();
    return s_Info.refCount > 0 && s_Info.status == RESOURCE_STATUS_VALID;
}

std::string ZResourceProvider::ToString() const
{
    return fmt::format("{} (RID={:016X}; ResIndex={}, ResStatus={}, ResRefCount={})", GetResourcePath(), GetResourceID().GetID(), (IsAvailable() ? std::to_string(m_ResourcePtr.m_nResourceIndex.val) : "N/A"), (IsAvailable() ? ResourceStatusToString(m_ResourcePtr.GetResourceInfo().status) : "N/A"), (IsAvailable() ? std::to_string(m_ResourcePtr.GetResourceInfo().refCount) : "N/A"));
}

bool ZResourceProvider::LoadResource(ZResourcePtr& p_ResourcePtr) const
{
    const auto& s_ResourceId = GetResourceID();

    if (!Globals::ResourceManager->GetResourcePtr(p_ResourcePtr, s_ResourceId, 0) || !p_ResourcePtr)
    {
        Logger::Debug(TAG "Resource '{}' ({:016X}) not loaded, attempting to load now.", m_sResourcePath, m_ResourceID.GetID());

        if (!Globals::ResourceManager->LoadResource(p_ResourcePtr, s_ResourceId) || !p_ResourcePtr)
        {
            Logger::Debug(TAG "Resource '{}' (:016X) failed to load", m_sResourcePath, m_ResourceID.GetID());

#if WORKAROUND_STUPID_GLACIER_RESOURCE_HANDLING
            // FIXME sometimes, failed resources cause crashes when switching between levels in different chunks.
            // It seems like something (maybe in GetResourcePtr or LoadResource) adds bogus refcounts to failed resources.
            // Since Glacier checks that all resources of a chunk are no longer referenced before unloading the chunk, this
            // causes crashes when switching between levels of different chunks.
            // Game even logs a message about it before crashing (how nice of them):
            // "Resource '|xxx|' has non-zero refcount '2' when unmounting package"
            auto& s_Info = p_ResourcePtr.GetResourceInfo();
            Logger::Debug(TAG "Resource '{}' ({:016X}) failed to load; status={}, refCount={}.", m_sResourcePath, m_ResourceID.GetID(), ResourceStatusToString(s_Info.status), s_Info.refCount);

            if (s_Info.status == EResourceStatus::RESOURCE_STATUS_FAILED && s_Info.refCount > 0)
            {
                Logger::Warn(TAG "Resource '{}' ({:016X}) failed to load but has refCount > 0. Fudging refcount to avoid crashes!", m_sResourcePath, m_ResourceID.GetID());

                s_Info.refCount = 0;

                // prevent destructor code of ZResourcePtr from trying to release the resource
                p_ResourcePtr.m_nResourceIndex = -1;
            }
#endif

            p_ResourcePtr = {};
            return false;
        }

        while (!Globals::ResourceManager->DoneLoading())
        {
            Logger::Debug("Waiting for resources to load (left: {})!", Globals::ResourceManager->m_nNumProcessing);
            Globals::ResourceManager->Update(true);
        }
    }

    auto& s_Info = p_ResourcePtr.GetResourceInfo();
    Logger::Debug(TAG "Resource '{}' ({:016X}) loaded; status={}, refCount={}.", m_sResourcePath, m_ResourceID.GetID(), ResourceStatusToString(s_Info.status), s_Info.refCount);

#if WORKAROUND_STUPID_GLACIER_RESOURCE_HANDLING
    // FIXME sometimes, resources are valid but have negative refcounts?
    // most noticeable when re-loading the scene multiple times.
    // Probably something in either the SDK or Glacier decrements the refcount too much (?), idk what tho.
    if (s_Info.status == EResourceStatus::RESOURCE_STATUS_VALID && s_Info.refCount < 1)
    {
        Logger::Warn(TAG "Resource '{}' ({:016X}) is valid but has refCount < 1 (refCount={}). Fudging higher refcount to make valid!", m_sResourcePath, m_ResourceID.GetID(), s_Info.refCount);

        s_Info.refCount = 1;
    }
#endif

    return !!p_ResourcePtr;
}