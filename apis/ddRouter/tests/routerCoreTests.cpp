/* Copyright (C) 2026 Advanced Micro Devices, Inc. All rights reserved. */

#include <gpuopen.h>
#include <unordered_map>
#include <mutex>
#include <deque>
#include <vector>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <unordered_set>
#include <memory>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <listener/transportThread.h>
#include <listener/transports/abstractListenerTransport.h>
#include <listener/clientmanagers/abstractClientManager.h>

// Expose the synchronous handler and locks without starting router threads.
#define private public
#include <listener/routerCore.h>
#undef private
#include <protocols/systemProtocols.h>
#include "../src/listener/routerCore.cpp"

using namespace DevDriver;
using SystemProtocol::SystemMessage;

static void Require(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

struct TestTransport final : IListenerTransport
{
    TransportHandle handle = 0;
    std::vector<MessageBuffer> sent;

    Result Enable(RouterCore*, TransportHandle value) override { handle = value; return Result::Success; }
    Result ReceiveMessage(ConnectionInfo&, MessageBuffer&, uint32) override { return Result::NotReady; }
    Result TransmitMessage(const ConnectionInfo&, const MessageBuffer& message) override
    {
        sent.push_back(message);
        return Result::Success;
    }
    Result TransmitBroadcastMessage(const MessageBuffer&) override { return Result::Success; }
    Result Disable() override { return Result::Success; }
    TransportHandle GetHandle() override { return handle; }
    bool ForwardingConnection() override { return false; }
    const char* GetTransportName() override { return "in-memory"; }
};

struct Fixture
{
    RouterCore core;
    std::shared_ptr<TestTransport> transport = std::make_shared<TestTransport>();

    Fixture()
    {
        core.m_clientId = 1;
        Require(core.RegisterTransport(transport) == Result::Success, "register transport");
    }

    MessageContext Message(SystemMessage kind)
    {
        MessageContext context = {};
        context.connectionInfo.handle = transport->handle;
        context.connectionInfo.size = 1;
        context.connectionInfo.data[0] = 9;
        context.message.header.srcClientId = 42;
        context.message.header.dstClientId = 1;
        context.message.header.protocolId = Protocol::System;
        context.message.header.messageId = static_cast<MessageCode>(kind);
        context.message.header.payloadSize = sizeof(ClientInfoStruct);
        ClientInfoStruct info = {};
        strcpy_s(info.clientName, "synthetic-client");
        strcpy_s(info.clientDescription, "offline-router-test");
        info.processId = 1234;
        std::memcpy(context.message.payload, &info, sizeof(info));
        return context;
    }

    void CheckIdentified()
    {
        const auto* client = core.FindClientById(42);
        Require(client != nullptr, "client inserted");
        Require(client->clientInfo.hasBeenIdentified, "client identified");
        Require(client->clientInfo.clientPid == 1234, "PID copied");
        Require(std::strcmp(client->clientInfo.clientName, "synthetic-client") == 0, "name copied");
        Require(std::strcmp(client->clientInfo.clientDescription, "offline-router-test") == 0, "description copied");
    }
};

static void FirstInfo()
{
    Fixture f;
    f.core.ProcessRouterMessage(f.Message(SystemMessage::ClientInfo));
    f.CheckIdentified();
    Require(f.core.m_transportMap.at(f.transport->handle).clientMap.count(42) == 1, "transport index inserted");
    Require(f.transport->sent.empty(), "no redundant query");
}

static void ExistingInfo()
{
    Fixture f;
    const auto context = f.Message(SystemMessage::ClientInfo);
    {
        std::lock_guard<std::mutex> clients(f.core.m_clientMutex);
        std::lock_guard<std::mutex> transports(f.core.m_transportMutex);
        f.core.AddClient(42, context.connectionInfo, false);
    }
    f.core.ProcessRouterMessage(context);
    f.CheckIdentified();
    Require(f.transport->sent.empty(), "no redundant query");
}

static void ConnectedThenInfo()
{
    Fixture f;
    f.core.ProcessRouterMessage(f.Message(SystemMessage::ClientConnected));
    Require(f.transport->sent.size() == 1, "one discovery query");
    Require(f.transport->sent[0].header.messageId == static_cast<MessageCode>(SystemMessage::QueryClientInfo),
            "discovery query type");
    f.core.ProcessRouterMessage(f.Message(SystemMessage::ClientInfo));
    f.CheckIdentified();
    Require(f.transport->sent.size() == 1, "no additional query");
}

static void RemovedTransport()
{
    Fixture f;
    const auto context = f.Message(SystemMessage::ClientInfo);
    std::unique_lock<std::mutex> clients(f.core.m_clientMutex);
    const auto owners = f.transport.use_count();
    std::thread worker([&] { f.core.ProcessRouterMessage(context); });
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while ((f.transport.use_count() == owners) && (std::chrono::steady_clock::now() < deadline))
    {
        std::this_thread::yield();
    }
    const bool captured = f.transport.use_count() > owners;
    if (captured)
    {
        // Model RemoveTransport's map erase after the shared_ptr snapshot.
        std::lock_guard<std::mutex> transports(f.core.m_transportMutex);
        f.core.m_transportMap.erase(f.transport->handle);
    }
    clients.unlock();
    worker.join();
    Require(captured, "worker took transport snapshot");
    Require(f.core.m_clientMap.empty(), "removed transport cannot add client");
    Require(f.transport->sent.empty(), "no query to removed transport");
}

int main(int argc, char** argv)
{
    try
    {
        Require(argc == 2, "expected test case name");
        if (std::strcmp(argv[1], "first_info") == 0) FirstInfo();
        else if (std::strcmp(argv[1], "existing_info") == 0) ExistingInfo();
        else if (std::strcmp(argv[1], "connected_then_info") == 0) ConnectedThenInfo();
        else if (std::strcmp(argv[1], "removed_transport") == 0) RemovedTransport();
        else throw std::runtime_error("unknown test case");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
