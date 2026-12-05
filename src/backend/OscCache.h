/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   OscCache.h
 * Author: onkel
 *
 * Created on March 19, 2022, 8:31 AM
 */

#ifndef OSCCACHE_H
#define OSCCACHE_H

#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <set>
#include <lo/lo.h>
#include "IOMixer.h"
#include "IOCacheCallbackHandler.h"
#include "IOscMessage.h"
#include "ISerializer.h"


typedef struct func1_t {
    const char** func1;
    int count;
} func1_t;
typedef struct funcs_t {
    func1_t** funcs;
    int count;
} funcs_t;
typedef struct object_t {
    int count;
    const char* name;
    funcs_t funcs;
    int num_idx_digits;
    
} object_t;
typedef struct objects_t {
    object_t* objs;
    int count;
} objects_t;

class OscCache : ISerializer {
public:
    OscCache();
    OscCache(const OscCache& orig);
    virtual ~OscCache();
    
    IOscMessage* AddCacheMessage(std::string, const char*);
    IOscMessage* AddCacheMessage(std::string, const char*, const char*);
    void ReleaseCacheMessage(std::string);
    
    bool NewMessage(IOscMessage* msg);
    bool ProcessMessage(const char*, lo_message);

    bool GetCachedValue(std::string path, float*);
    bool GetCachedValue(std::string path, int*);
    bool GetCachedValue(std::string path, std::string*);
    
    size_t GetCacheSize() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_cache.size();
    }

    void SetCallback_handler(IOCacheCallbackHandler* callback_handler) {
        m_callback_handler = callback_handler;
    }
    
    IOscMessage* GetCachedMsg(std::string);
    
    bool ReadAllFromMixer(IOMixer*, std::chrono::milliseconds timeout = std::chrono::seconds(30), size_t batch_size = 32);
    void CancelReadAll();
    void WriteAllToMixer(IOMixer*);
    void Dump();    
    
    // Implementation ISerializer
    void Save(std::string location);
    void Load(std::string location);
    
private:
    
    std::map<std::string, IOscMessage*> m_cache;
    IOCacheCallbackHandler* m_callback_handler;
    mutable std::mutex m_mutex;
    std::condition_variable m_read_all_cv;
    std::set<std::string> m_pending_reads;
    bool m_read_all_active = false;
    bool m_read_all_cancelled = false;

    void NotifyReadPath(const std::string& path);

};

#endif /* OSCCACHE_H */

