#ifndef PLUGIN_DECLARATIONS_H
#define PLUGIN_DECLARATIONS_H

#define PLUGIN_HANDLER_VERSION_MAJOR 4
#define PLUGIN_HANDLER_VERSION_MINOR 000

typedef enum {
    P_ERROR_WARNING,
    P_ERROR_DISABLE,
    P_ERROR_TERMINATE
} Plugin_Err;

typedef enum {
    P_HASH_SHA1,
    P_HASH_SHA256,
    P_HASH_TIGER
} pluginHash_t;

typedef enum {
    P_CIPHER_AES,
    P_CIPHER_SERPENT
} pluginCipher_t;

typedef struct {
    int major;
    int minor;
} version_t;

typedef struct {
    version_t handlerVersion;
    version_t pluginVersion;
    char fullName[64];
    char shortDescription[128];
    char longDescription[1024];
} pluginInfo_t;

#endif // PLUGIN_DECLARATIONS_H

