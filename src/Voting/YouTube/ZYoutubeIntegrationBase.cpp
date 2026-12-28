#include "ZYoutubeIntegrationBase.h"

#include <Logging.h>
#include <imgui.h>
#include <IconsMaterialDesign.h>

#include "Client/ZYoutubeAuthHandler.h"
#include "Client/ZYoutubeBroadcastConnection.h"
#include "Client/ZAuthToken.h"

#include "Helpers/Utils.h"
#include "Helpers/Math.h"

#define TAG "[ZYoutubeIntegrationBase] "

ZYoutubeIntegrationBase::ZYoutubeIntegrationBase(const bool p_bReadOnly)
    : m_pYoutubeAuth(std::make_unique<ZYoutubeAuthHandler>("200073485619-fc2jvhk4rsqve7lfv93s888al922phbi.apps.googleusercontent.com", p_bReadOnly)),
      m_pCurrentBroadcast(nullptr)
{
    m_pYoutubeAuth->SetOnAuthTokenReceivedCallback(
        [this](std::shared_ptr<ZAuthToken> p_pToken) {
            this->ConnectCurrentBroadcast();
        }
    );
}

void ZYoutubeIntegrationBase::Deactivate()
{
    Disconnect();
}

void ZYoutubeIntegrationBase::DrawConfigUI()
{
    if (!m_pYoutubeAuth)
    {
        return;
    }

    const auto& s_Style = ImGui::GetStyle();
    ImGui::PushStyleColor(ImGuiCol_Text, s_Style.Colors[ImGuiCol_TextDisabled]);
    ImGui::TextWrapped("YouTube Integration is experimental. Please report any issues you encounter.");
    ImGui::PopStyleColor();

    if (m_pYoutubeAuth->IsAuthorized())
    {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), ICON_MD_CHECK_CIRCLE " Connected to YouTube");

        ImGui::SameLine();
        if (const auto s_pBroadcast = GetCurrentBroadcast(); s_pBroadcast && s_pBroadcast->IsConnected())
        {
            ImGui::TextDisabled("(%s)", s_pBroadcast->GetBroadcastInfo().m_sTitle.c_str());
        }
        else
        {
            ImGui::TextDisabled("(No active broadcast)");
        }

        ImGui::SameLine();

        if (ImGui::Button(ICON_MD_REFRESH))
        {
            ConnectCurrentBroadcast();
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Reconnect to broadcast.");
        }

        if (ImGui::Button(ICON_MD_LINK_OFF " Disconnect"))
        {
            Disconnect();
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Disconnect from YouTube");
        }
    }
    else
    {
        ImGui::TextWrapped("Connect to YouTube to enable viewers voting for effects.");

        if (ImGui::Button(ICON_MD_LINK " Connect to YouTube"))
        {
            m_pYoutubeAuth->StartAuthorization(true);
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Opens your browser to authorize the mod with your Google account.");
        }

        ImGui::SameLine();

        if (ImGui::Button(ICON_MD_CONTENT_COPY))
        {
            m_pYoutubeAuth->StartAuthorization(false);
            Utils::CopyToClipboard(m_pYoutubeAuth->GetAuthorizationUrl());
        }

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("Copy authorization URL to your clipboard.");
        }
    }
}

void ZYoutubeIntegrationBase::StartVote(const std::vector<std::shared_ptr<IChaosEffect>>& p_aOptions)
{
    m_aActiveVote = p_aOptions;
    StartVoteImpl();
}

std::shared_ptr<IChaosEffect> ZYoutubeIntegrationBase::EndVote()
{
    if (auto s_pEffect = EndVoteImpl())
    {
        m_aActiveVote.clear();
        return s_pEffect;
    }

    // fallback to random selection
    Logger::Debug(TAG "Voting failed, fallback to random selection");
    if (m_aActiveVote.empty())
    {
        return nullptr;
    }

    auto s_pEffect = Math::SelectRandomElement(m_aActiveVote);
    m_aActiveVote.clear();
    return s_pEffect;
}

std::shared_ptr<ZYoutubeBroadcastConnection> ZYoutubeIntegrationBase::GetCurrentBroadcast() const
{
    std::lock_guard s_Lock(m_CurrentBroadcastMutex);
    return m_pCurrentBroadcast;
}

void ZYoutubeIntegrationBase::SetCurrentBroadcast(std::shared_ptr<ZYoutubeBroadcastConnection> p_pBroadcast)
{
    // after the swap, p_pBroadcast holds the previous connection. it is released outside of the lock,
    // since closing a connection waits for its polling thread.
    std::lock_guard s_Lock(m_CurrentBroadcastMutex);
    m_pCurrentBroadcast.swap(p_pBroadcast);
}

void ZYoutubeIntegrationBase::ConnectCurrentBroadcast()
{
    const auto s_pAuthToken = m_pYoutubeAuth->GetAuthToken();
    if (!s_pAuthToken)
    {
        SetCurrentBroadcast(nullptr);
        return;
    }

    const auto s_pBroadcast = std::make_shared<ZYoutubeBroadcastConnection>(s_pAuthToken);
    SetCurrentBroadcast(s_pBroadcast);
    if (s_pBroadcast->IsConnected())
    {
        Logger::Debug(TAG "Connected to broadcast {}", s_pBroadcast->GetBroadcastInfo().m_sTitle);
        OnBroadcastConnected();
    }
    else
    {
        Logger::Warn(TAG "Failed to connect to active broadcast. Is there a currently active live stream?");
    }
}

void ZYoutubeIntegrationBase::Disconnect()
{
    m_pYoutubeAuth->ClearAuthToken();
    SetCurrentBroadcast(nullptr);
}
