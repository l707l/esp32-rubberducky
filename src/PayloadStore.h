#pragma once
#include <vector>
#include <cstdint>

struct PayloadEntry {
    char     name[64];
    char     filepath[128];
    uint32_t size;
    bool     enabled;
};

class PayloadStore {
public:
    PayloadStore();

    // Initialize storage (SPIFFS or SD)
    bool begin();

    // List all payloads (.txt / .ducky files)
    int list(PayloadEntry entries[], int maxEntries);

    // Load a payload into a buffer (must be freed by caller)
    char* loadPayload(const char* filepath, size_t* outSize);

    // Save a payload from buffer
    bool savePayload(const char* name, const char* script, size_t len);

    // Delete a payload
    bool deletePayload(const char* filepath);

    // Get payload count
    int count() const { return m_count; }

    // Rename a payload
    bool renamePayload(const char* oldPath, const char* newName);

    // Create default demo payloads
    void createDemoPayloads();

private:
    bool m_init;
    int  m_count;
    PayloadEntry m_entries[32];
};
