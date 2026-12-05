#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "backend/IOMessageHandler.h"
#include "backend/IOMixer.h"
#include "backend/IOscMessage.h"
#include "backend/IOCacheCallbackHandler.h"
#include "backend/OscCache.h"
#include "backend/OscMessage.h"

class TestCacheCallback : public IOCacheCallbackHandler {
public:
    int NewMessageCallback(IOscMessage*) override { return 0; }
    int UpdateMessageCallback(IOscMessage*) override { return 0; }
};

class FakeMixer : public IOMixer {
public:
    enum class ReplyMode { immediate, reordered, silent, disconnect };

    FakeMixer(OscCache& cache, ReplyMode mode) : m_cache(cache), m_mode(mode) {
        if (m_mode == ReplyMode::reordered) {
            m_reply_thread = std::thread([this] { ReplyWorker(); });
        }
    }

    ~FakeMixer() override {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stopping = true;
        }
        m_cv.notify_all();
        if (m_reply_thread.joinable()) {
            m_reply_thread.join();
        }
    }

    int Connect(std::string) override { m_connected = true; return 0; }
    int Disconnect() override { m_connected = false; m_cache.CancelReadAll(); return 0; }
    int IsConnected() override { return m_connected; }
    int Start() override { return 0; }
    void SetMessageHandler(IOMessageHandler*) override {}
    void PauseCallbackHandler(bool) override {}
    IOscMessage* AddCacheMessage(std::string path, const char* types) override {
        return m_cache.AddCacheMessage(path, types);
    }
    IOscMessage* AddCacheMessage(std::string path, const char* types, const char* value) override {
        return m_cache.AddCacheMessage(path, types, value);
    }
    void ReleaseCacheMessage(std::string path) override { m_cache.ReleaseCacheMessage(path); }
    IOscMessage* GetCachedMessage(std::string path) override { return m_cache.GetCachedMsg(path); }
    void Save(std::string) override {}
    void Load(std::string) override {}
    bool ReadAll() override { return m_cache.ReadAllFromMixer(this); }
    void WriteAll() override {}
    size_t GetCacheSize() override { return m_cache.GetCacheSize(); }
    void DumpCache() override {}
    void SendFloat(std::string, float) override {}
    void SendInt(std::string, int) override {}
    void SendString(std::string, std::string) override {}

    void Send(std::string path) override {
        ++m_sent;
        if (m_mode == ReplyMode::disconnect) {
            m_connected = false;
            m_cache.CancelReadAll();
        } else if (m_mode == ReplyMode::immediate) {
            Reply(path);
        } else if (m_mode == ReplyMode::reordered) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_requests.push_back(std::move(path));
            }
            m_cv.notify_one();
        }
    }

    size_t SentCount() const { return m_sent; }

private:
    void Reply(const std::string& path) {
        OscMessage msg(path, "i");
        msg.GetVal(0)->SetInteger(1);
        m_cache.NewMessage(&msg);
    }

    void ReplyWorker() {
        while (true) {
            std::vector<std::string> batch;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this] { return m_stopping || !m_requests.empty(); });
                if (m_stopping && m_requests.empty()) {
                    return;
                }
                m_cv.wait_for(lock, std::chrono::milliseconds(2), [this] {
                    return m_stopping || m_requests.size() >= 32;
                });
                batch.swap(m_requests);
            }
            std::reverse(batch.begin(), batch.end());
            for (const std::string& path : batch) {
                Reply(path);
            }
        }
    }

    OscCache& m_cache;
    ReplyMode m_mode;
    bool m_connected = true;
    size_t m_sent = 0;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::vector<std::string> m_requests;
    bool m_stopping = false;
    std::thread m_reply_thread;
};

bool TestReorderedReplies() {
    OscCache cache;
    TestCacheCallback callback;
    cache.SetCallback_handler(&callback);
    FakeMixer mixer(cache, FakeMixer::ReplyMode::reordered);
    const bool loaded = cache.ReadAllFromMixer(&mixer, std::chrono::seconds(5), 32);
    return loaded && mixer.SentCount() > 32 && cache.GetCacheSize() > 32;
}

bool TestTimeout() {
    OscCache cache;
    TestCacheCallback callback;
    cache.SetCallback_handler(&callback);
    FakeMixer mixer(cache, FakeMixer::ReplyMode::silent);
    const auto start = std::chrono::steady_clock::now();
    const bool loaded = cache.ReadAllFromMixer(&mixer, std::chrono::milliseconds(5), 32);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    return !loaded && elapsed < std::chrono::seconds(1);
}

bool TestDisconnect() {
    OscCache cache;
    TestCacheCallback callback;
    cache.SetCallback_handler(&callback);
    FakeMixer mixer(cache, FakeMixer::ReplyMode::disconnect);
    const bool loaded = cache.ReadAllFromMixer(&mixer, std::chrono::seconds(5), 32);
    return !loaded && mixer.SentCount() == 1;
}

int main() {
    if (!TestReorderedReplies() || !TestTimeout() || !TestDisconnect()) {
        std::cerr << "Mixer cache startup test failed." << std::endl;
        return EXIT_FAILURE;
    }
    std::cout << "Mixer cache startup tests passed." << std::endl;
    return EXIT_SUCCESS;
}