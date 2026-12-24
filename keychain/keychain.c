// Generic-password items in the user's Keychain, through the SecItem API (the same calls
// exist on iOS). Every item is one secret under a (service, account) pair. Nothing here
// logs or prints: a secret only ever moves between the Keychain and the caller's buffer.
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <stdint.h>
#include <string.h>

// Results shared with keychain.blood.
#define STEM_KC_MISSING (-1)   // no such item
#define STEM_KC_SMALL (-2)     // the caller's buffer is too small
#define STEM_KC_LOCKED (-3)    // the Keychain is locked or may not be asked (no window session)
#define STEM_KC_DENIED (-4)    // the person or the system said no
#define STEM_KC_FAILED (-5)    // anything else

static int32_t result_of(OSStatus s) {
    switch (s) {
    case errSecSuccess: return 0;
    case errSecItemNotFound: return STEM_KC_MISSING;
    case errSecInteractionNotAllowed:
    case errSecNotAvailable:
    case errSecNoSuchKeychain: return STEM_KC_LOCKED;
    case errSecAuthFailed:
    case errSecUserCanceled:
    case errSecMissingEntitlement: return STEM_KC_DENIED;
    default: return STEM_KC_FAILED;
    }
}

// The query that names one item. The caller releases it.
static CFMutableDictionaryRef item(const uint8_t *service, size_t service_len, const uint8_t *account, size_t account_len) {
    CFMutableDictionaryRef q = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!q) return NULL;
    CFStringRef s = CFStringCreateWithBytes(NULL, service, (CFIndex)service_len, kCFStringEncodingUTF8, false);
    CFStringRef a = CFStringCreateWithBytes(NULL, account, (CFIndex)account_len, kCFStringEncodingUTF8, false);
    if (!s || !a) {
        if (s) CFRelease(s);
        if (a) CFRelease(a);
        CFRelease(q);
        return NULL;
    }
    CFDictionarySetValue(q, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(q, kSecAttrService, s);
    CFDictionarySetValue(q, kSecAttrAccount, a);
    CFRelease(s);
    CFRelease(a);
    return q;
}

// Copies the secret into `out`. Returns its length, or one of the negative results.
int64_t stem_keychain_get(const uint8_t *service, size_t service_len, const uint8_t *account, size_t account_len, uint8_t *out, size_t cap) {
    CFMutableDictionaryRef q = item(service, service_len, account, account_len);
    if (!q) return STEM_KC_FAILED;
    CFDictionarySetValue(q, kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(q, kSecMatchLimit, kSecMatchLimitOne);
    CFTypeRef found = NULL;
    OSStatus s = SecItemCopyMatching(q, &found);
    CFRelease(q);
    if (s != errSecSuccess) return result_of(s);
    if (!found || CFGetTypeID(found) != CFDataGetTypeID()) {
        if (found) CFRelease(found);
        return STEM_KC_FAILED;
    }
    CFIndex n = CFDataGetLength((CFDataRef)found);
    int64_t result = (int64_t)n;
    if ((size_t)n > cap) result = STEM_KC_SMALL;
    else if (n > 0) memcpy(out, CFDataGetBytePtr((CFDataRef)found), (size_t)n);
    CFRelease(found);
    return result;
}

// Stores the secret, replacing the item if it is there. Returns 0 or a negative result.
int32_t stem_keychain_set(const uint8_t *service, size_t service_len, const uint8_t *account, size_t account_len, const uint8_t *secret, size_t secret_len) {
    CFMutableDictionaryRef q = item(service, service_len, account, account_len);
    if (!q) return STEM_KC_FAILED;
    CFDataRef data = CFDataCreate(NULL, secret, (CFIndex)secret_len);
    if (!data) {
        CFRelease(q);
        return STEM_KC_FAILED;
    }
    const void *keys[] = { kSecValueData };
    const void *values[] = { data };
    CFDictionaryRef change = CFDictionaryCreate(NULL, keys, values, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    OSStatus s = change ? SecItemUpdate(q, change) : errSecAllocate;
    if (change) CFRelease(change);
    if (s == errSecItemNotFound) {
        CFDictionarySetValue(q, kSecValueData, data);
        s = SecItemAdd(q, NULL);
    }
    CFRelease(data);
    CFRelease(q);
    return result_of(s);
}

// Removes the item. Removing one that is not there is a success.
int32_t stem_keychain_remove(const uint8_t *service, size_t service_len, const uint8_t *account, size_t account_len) {
    CFMutableDictionaryRef q = item(service, service_len, account, account_len);
    if (!q) return STEM_KC_FAILED;
    OSStatus s = SecItemDelete(q);
    CFRelease(q);
    return s == errSecItemNotFound ? 0 : result_of(s);
}
