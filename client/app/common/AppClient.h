//
// Copyright 2023 - 2026 (C). Alex Robenko. All rights reserved.
//
// SPDX-License-Identifier: MPL-2.0
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.

#pragma once

#include "ProgramOptions.h"
#include "Session.h"

#include "client.h"

#include <boost/asio.hpp>

#include <functional>
#include <iosfwd>

namespace cc_mqtt5_client_app
{

class AppClient
{
    struct ClientDeleter
    {
        void operator()(CC_Mqtt5Client* ptr)
        {
            ::cc_mqtt5_client_free(ptr);
        }
    };

public:
    bool start(int argc, const char* argv[]);
    bool startSession();

    static std::string toString(CC_Mqtt5ErrorCode val);
    static std::string toString(CC_Mqtt5AsyncOpStatus val);
    static std::string toString(CC_Mqtt5ReasonCode val);
    static std::string toString(const std::uint8_t* data, unsigned dataLen, bool forceBinary = false);
    void print(const CC_Mqtt5DisconnectInfo& info) const;
    void print(const CC_Mqtt5MessageInfo& info, bool printMessage = true) const;
    void print(const CC_Mqtt5ConnectResponse& response) const;
    void print(const CC_Mqtt5PublishResponse& response) const;
    void print(const CC_Mqtt5SubscribeResponse& response) const;

protected:
    struct UserPropInfo
    {
        std::string m_key;
        std::string m_value;
    };

    using UserPropInfosList = std::vector<UserPropInfo>;

    AppClient(boost::asio::io_context& io, ProgramOptions& opts, int& result);
    ~AppClient() = default;

    CC_Mqtt5ClientHandle client()
    {
        return m_client.get();
    }

    boost::asio::io_context& io()
    {
        return m_io;
    }

    ProgramOptions& opts()
    {
        return m_opts;
    }

    bool sendConnect(CC_Mqtt5ConnectHandle connect);

    std::ostream& logError() const;
    std::ostream& logInfo() const;
    std::ostream& logDebug() const;

    void doTerminate(int result = 1);
    void doComplete();

    virtual bool startImpl();
    virtual void brokerConnectedImpl();
    virtual void brokerDisconnectedImpl(CC_Mqtt5BrokerDisconnectReason reason, const CC_Mqtt5DisconnectInfo* info);
    virtual void messageReceivedImpl(const CC_Mqtt5MessageInfo* info);
    virtual void connectCompleteImpl(CC_Mqtt5AsyncOpStatus status, const CC_Mqtt5ConnectResponse* response);
    virtual std::string clientIdImpl() const;
    virtual std::string logPrefixImpl() const;

    static std::vector<std::uint8_t> parseBinaryData(const std::string& val);
    static std::vector<UserPropInfo> parseUserProps(const std::vector<std::string>& props);

private:
    using ClientPtr = std::unique_ptr<CC_Mqtt5Client, ClientDeleter>;
    using Timer = boost::asio::steady_timer;
    using Clock = Timer::clock_type;
    using Timestamp = Timer::time_point;

    void nextTickProgramInternal(unsigned duration);
    unsigned cancelNextTickWaitInternal();
    void sendDataInternal(const unsigned char* buf, unsigned bufLen);
    bool createSession();

    static void sendDataCb(void* data, const unsigned char* buf, unsigned bufLen);
    static void brokerDisconnectedCb(void* data, CC_Mqtt5BrokerDisconnectReason reason, const CC_Mqtt5DisconnectInfo* info);
    static void messageReceivedCb(void* data, const CC_Mqtt5MessageInfo* info);
    static void logMessageCb(void* data, const char* msg);
    static void nextTickProgramCb(void* data, unsigned duration);
    static unsigned cancelNextTickWaitCb(void* data);
    static void connectCompleteCb(void* data, CC_Mqtt5AsyncOpStatus status, const CC_Mqtt5ConnectResponse* response);

    boost::asio::io_context& m_io;
    ProgramOptions& m_opts;
    int& m_result;
    Timer m_timer;
    Timestamp m_lastWaitProgram;
    ClientPtr m_client;
    SessionPtr m_session;
};

} // namespace cc_mqtt5_client_app
