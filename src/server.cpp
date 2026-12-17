#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#endif

#include "server.h"
#include "blockchain.h"
#include "persistence.h"
#include "state.h"
#include "tickets.h"
#include "transactions.h"
#include "types.h"

#include "httplib.h"
#include "json.hpp"

#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>

using json = nlohmann::json;
using namespace std;

namespace
{
mutex stateMutex;

string getCorsOrigin()
{
    const char* envOrigin = getenv("CORS_ORIGIN");
    if (envOrigin != nullptr && envOrigin[0] != '\0')
        return string(envOrigin);
    return "*";
}

void setCorsHeaders(httplib::Response& res)
{
    res.set_header("Access-Control-Allow-Origin", getCorsOrigin());
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

void sendJson(httplib::Response& res, int status, const json& body)
{
    setCorsHeaders(res);
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

void sendError(httplib::Response& res, int status, const string& message)
{
    sendJson(res, status, {{"error", message}});
}

json serializeTx(const Transaction& tx)
{
    return {
        {"transactionId", tx.transactionID},
        {"type", tx.type},
        {"sender", tx.sender},
        {"receiver", tx.receiver},
        {"eventId", tx.eventID},
        {"ticketId", tx.ticketID},
        {"amount", tx.amount},
        {"fee", tx.fee},
        {"timestamp", tx.timestamp},
        {"signature", tx.signature},
        {"status", tx.status}
    };
}

json serializeBlock(const Block* b)
{
    json txs = json::array();
    for (int i = 0; i < b->transactionCount; i++)
    {
        txs.push_back(serializeTx(b->transactions[i]));
    }
    return {
        {"index", b->blockNumber},
        {"timestamp", b->timestamp},
        {"hash", b->currentHash},
        {"prevHash", b->previousHash},
        {"merkleRoot", b->merkleRoot},
        {"nonce", b->nonce},
        {"difficulty", b->difficulty},
        {"transactionCount", b->transactionCount},
        {"transactions", txs}
    };
}

json serializeWallet(const Wallet& w)
{
    return {
        {"walletId", w.walletID},
        {"ownerName", w.ownerName},
        {"publicKey", w.publicKey},
        {"balance", w.balance},
        {"isPoAOrganizer", w.isPoAOrganizer}
    };
}

json serializeEvent(const Event& e)
{
    return {
        {"eventId", e.eventID},
        {"eventName", e.eventName},
        {"basePrice", e.basePrice},
        {"totalSupply", e.totalSupply},
        {"mintedCount", e.mintedCount},
        {"organizerId", e.organizerID}
    };
}

json serializeTicket(const Ticket& t)
{
    return {
        {"ticketId", t.ticketID},
        {"eventId", t.eventID},
        {"ownerId", t.ownerID},
        {"originalPrice", t.originalPrice},
        {"state", t.state},
        {"qrPassSeal", t.qrPassSeal}
    };
}
} // namespace

void startServer(int port)
{
    httplib::Server svr;

    // Handle CORS preflight requests
    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        setCorsHeaders(res);
        res.status = 204;
    });

    // Health check
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        sendJson(res, 200, {{"status", "ok"}});
    });

    // Global state metrics
    svr.Get("/api/state", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        sendJson(res, 200, {
            {"walletCount", walletCount},
            {"mempoolCount", mempoolCount},
            {"eventCount", eventCount},
            {"ticketCount", ticketCount},
            {"blockCount", chain.blockCount},
            {"difficulty", chain.difficulty},
            {"miningReward", chain.miningReward},
            {"totalBlocksMined", totalBlocksMined},
            {"totalTxConfirmed", totalTxConfirmed},
            {"totalTxRejected", totalTxRejected},
            {"totalHashAttempts", totalHashAttempts},
            {"totalMiningTime", totalMiningTime},
            {"totalFeesCollected", totalFeesCollected}
        });
    });

    // Full blockchain explorer
    svr.Get("/api/chain", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        json blocks = json::array();
        Block* curr = chain.genesis;
        while (curr != nullptr)
        {
            blocks.push_back(serializeBlock(curr));
            curr = curr->next;
        }
        sendJson(res, 200, {{"blockCount", chain.blockCount}, {"blocks", blocks}});
    });

    // Wallets
    svr.Get("/api/wallets", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        json arr = json::array();
        for (int i = 0; i < walletCount; i++)
            arr.push_back(serializeWallet(wallets[i]));
        sendJson(res, 200, {{"wallets", arr}});
    });

    svr.Post("/api/wallets", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (const exception&)
        {
            sendError(res, 400, "Invalid JSON body.");
            return;
        }

        if (!body.contains("walletId") || !body.contains("ownerName") || !body.contains("balance"))
        {
            sendError(res, 400, "Missing required fields: walletId, ownerName, balance.");
            return;
        }

        string walletId    = body.at("walletId").get<string>();
        string ownerName   = body.at("ownerName").get<string>();
        double balance     = body.at("balance").get<double>();
        bool isOrganizer   = body.value("isPoAOrganizer", false);

        lock_guard<mutex> lock(stateMutex);
        Wallet created;
        string errMsg;
        if (!createWalletCore(walletId, ownerName, balance, isOrganizer, created, errMsg))
        {
            sendError(res, 400, errMsg);
            return;
        }
        if (!saveData())
        {
            sendError(res, 500, "Wallet created in memory, but failed to persist data.");
            return;
        }
        sendJson(res, 201, {{"wallet", serializeWallet(created)}});
    });

    // Events
    svr.Get("/api/events", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        json arr = json::array();
        for (int i = 0; i < eventCount; i++)
            arr.push_back(serializeEvent(events[i]));
        sendJson(res, 200, {{"events", arr}});
    });

    svr.Post("/api/events", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (const exception&)
        {
            sendError(res, 400, "Invalid JSON body.");
            return;
        }

        if (!body.contains("organizerId") || !body.contains("eventName") ||
            !body.contains("basePrice") || !body.contains("totalSupply"))
        {
            sendError(res, 400, "Missing required fields: organizerId, eventName, basePrice, totalSupply.");
            return;
        }

        string organizerId = body.at("organizerId").get<string>();
        string eventName   = body.at("eventName").get<string>();
        double basePrice   = body.at("basePrice").get<double>();
        int totalSupply    = body.at("totalSupply").get<int>();

        lock_guard<mutex> lock(stateMutex);
        Event created;
        string errMsg;
        if (!createEventCore(organizerId, eventName, basePrice, totalSupply, created, errMsg))
        {
            sendError(res, 400, errMsg);
            return;
        }
        if (!saveData())
        {
            sendError(res, 500, "Event created in memory, but failed to persist data.");
            return;
        }
        sendJson(res, 201, {{"event", serializeEvent(created)}});
    });

    // Tickets
    svr.Get("/api/tickets", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        json arr = json::array();
        for (int i = 0; i < ticketCount; i++)
            arr.push_back(serializeTicket(tickets[i]));
        sendJson(res, 200, {{"tickets", arr}});
    });

    // Mint a ticket (queues a MINT transaction into mempool)
    svr.Post("/api/tickets", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (const exception&)
        {
            sendError(res, 400, "Invalid JSON body.");
            return;
        }

        if (!body.contains("organizerId") || !body.contains("buyerId") || !body.contains("eventId"))
        {
            sendError(res, 400, "Missing required fields: organizerId, buyerId, eventId.");
            return;
        }

        string organizerId = body.at("organizerId").get<string>();
        string buyerId     = body.at("buyerId").get<string>();
        int eventId        = body.at("eventId").get<int>();
        double fee         = body.value("fee", 0.0);

        lock_guard<mutex> lock(stateMutex);
        Transaction created;
        string errMsg;
        if (!createTransactionCore("MINT", organizerId, buyerId, eventId, 0, 0.0, fee, created, errMsg))
        {
            sendError(res, 400, errMsg);
            return;
        }
        if (!saveData())
        {
            sendError(res, 500, "Mint transaction queued, but failed to persist data.");
            return;
        }
        sendJson(res, 201, {{"transaction", serializeTx(created)}});
    });

    // Mempool & Transactions
    svr.Get("/api/mempool", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        json arr = json::array();
        for (int i = 0; i < mempoolCount; i++)
            arr.push_back(serializeTx(mempool[i]));
        sendJson(res, 200, {{"mempoolCount", mempoolCount}, {"transactions", arr}});
    });

    svr.Post("/api/transactions", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (const exception&)
        {
            sendError(res, 400, "Invalid JSON body.");
            return;
        }

        if (!body.contains("type") || !body.contains("sender"))
        {
            sendError(res, 400, "Missing required fields: type, sender.");
            return;
        }

        string type     = body.at("type").get<string>();
        string sender   = body.at("sender").get<string>();
        string receiver = body.value("receiver", "");
        int eventId     = body.value("eventId", 0);
        int ticketId    = body.value("ticketId", 0);
        double amount   = body.value("amount", 0.0);
        double fee      = body.value("fee", 0.0);

        lock_guard<mutex> lock(stateMutex);
        Transaction created;
        string errMsg;
        if (!createTransactionCore(type, sender, receiver, eventId, ticketId, amount, fee, created, errMsg))
        {
            sendError(res, 400, errMsg);
            return;
        }
        if (!saveData())
        {
            sendError(res, 500, "Transaction queued, but failed to persist data.");
            return;
        }
        sendJson(res, 201, {{"transaction", serializeTx(created)}});
    });

    // Mine block
    svr.Post("/api/mine", [](const httplib::Request& req, httplib::Response& res) {
        json body;
        try
        {
            body = json::parse(req.body);
        }
        catch (const exception&)
        {
            sendError(res, 400, "Invalid JSON body.");
            return;
        }

        if (!body.contains("minerId"))
        {
            sendError(res, 400, "Missing required field: minerId.");
            return;
        }

        string minerId = body.at("minerId").get<string>();

        lock_guard<mutex> lock(stateMutex);
        MineResult result = mineBlockCore(minerId);
        if (!result.success || result.block == nullptr)
        {
            sendError(res, 400, result.error);
            return;
        }
        if (!saveData())
        {
            sendError(res, 500, "Block mined, but failed to persist data.");
            return;
        }

        sendJson(res, 201, {
            {"block", serializeBlock(result.block)},
            {"packedTransactions", result.packedCount},
            {"collectedFees", result.collectedFees},
            {"attempts", result.attempts},
            {"elapsedSeconds", result.elapsedSeconds}
        });
    });

    // 6-point blockchain verifier
    svr.Get("/api/verify", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(stateMutex);
        VerifyResult vr = verifyBlockchainCore();
        if (!vr.hasGenesis)
        {
            sendError(res, 500, "Blockchain has no genesis block.");
            return;
        }

        json checks = json::array();
        for (const BlockCheckResult& b : vr.blocks)
        {
            checks.push_back({
                {"blockNumber", b.blockNumber},
                {"hash", b.hash},
                {"valid", b.valid},
                {"checks", {
                    {"blockNumber", b.numberValid},
                    {"previousHash", b.prevHashValid},
                    {"merkleRoot", b.merkleValid},
                    {"blockHash", b.hashValid},
                    {"powDifficulty", b.powValid},
                    {"signatures", b.signaturesValid}
                }},
                {"reason", b.reason}
            });
        }

        sendJson(res, 200, {
            {"allValid", vr.allValid},
            {"totalBlocks", vr.totalBlocks},
            {"blocks", checks}
        });
    });

    cout << "TicketChain HTTP server listening on 0.0.0.0:" << port << endl;
    if (!svr.listen("0.0.0.0", port))
    {
        cerr << "Error: Failed to bind HTTP server on port " << port << endl;
    }
}
