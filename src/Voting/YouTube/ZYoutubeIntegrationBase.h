#pragma once
#include "IVotingIntegration.h"

#include <memory>
#include <mutex>

class ZYoutubeAuthHandler;
class ZAuthToken;
class ZYoutubeBroadcastConnection;

class ZYoutubeIntegrationBase : public IVotingIntegration
{
  public:
    ZYoutubeIntegrationBase(const bool p_bReadOnly);

    void Deactivate() override;

    void StartVote(const std::vector<std::shared_ptr<IChaosEffect>>& p_aOptions) override;
    std::shared_ptr<IChaosEffect> EndVote() override;
    void DrawConfigUI() override;

  protected:
    std::unique_ptr<ZYoutubeAuthHandler> m_pYoutubeAuth;

    /**
     * Get the current broadcast connection, or nullptr if there is none.
     * The connection may be replaced by another thread at any time, so call this once and keep the result while using it.
     */
    std::shared_ptr<ZYoutubeBroadcastConnection> GetCurrentBroadcast() const;

    std::vector<std::shared_ptr<IChaosEffect>> m_aActiveVote;

    virtual void OnBroadcastConnected() = 0;

    virtual void StartVoteImpl() = 0;
    virtual std::shared_ptr<IChaosEffect> EndVoteImpl() = 0;

  private:
    mutable std::mutex m_CurrentBroadcastMutex;
    std::shared_ptr<ZYoutubeBroadcastConnection> m_pCurrentBroadcast;

    void SetCurrentBroadcast(std::shared_ptr<ZYoutubeBroadcastConnection> p_pBroadcast);
    void ConnectCurrentBroadcast();
    void Disconnect();
};
