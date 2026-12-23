// CoreMIDI input shim. One input port is connected to every MIDI source, including ones
// that appear later. CoreMIDI's receive thread decodes each message and pushes it into a
// single-producer single-consumer ring; Blood drains the ring with stem_midi_poll. The
// receive path takes no lock and allocates nothing.
//
// The client lives on a thread of its own with a run loop, because CoreMIDI delivers
// "a device was plugged in" to the run loop of the thread that created the client, and
// neither the app's audio thread nor a command-line tool has one to spare.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreMIDI/CoreMIDI.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

// What a ring entry is. These values are the low four bits of what stem_midi_poll returns.
enum { EV_NOTE_OFF = 1, EV_NOTE_ON = 2, EV_CONTROL = 3, EV_BEND = 4 };

#define RING 1024               // entries, a power of two
#define MAX_SOURCES 64

typedef struct { uint64_t host; uint32_t msg; } Ev;   // msg: kind | channel << 4 | a << 8 | b << 16

static Ev g_ring[RING];
static _Atomic uint32_t g_read, g_write;
static _Atomic uint64_t g_dropped;
static _Atomic uint32_t g_sources;
// 0 stopped, 1 starting, 2 running, negative: the step that failed.
static _Atomic int g_state;
// stem_midi_start stopped waiting for the thread; the thread must not go on to run.
static _Atomic int g_abandoned;

static MIDIClientRef g_client;
static MIDIPortRef g_port;
static MIDIEndpointRef g_test_source;
static pthread_t g_thread;
static CFRunLoopRef g_loop;
// Guards g_connected. Never taken on the receive thread.
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static MIDIEndpointRef g_connected[MAX_SOURCES];
static uint32_t g_nconnected;

// ---- receive path: no locks, no allocation ---------------------------------------------

static inline void push(uint64_t host, uint32_t kind, uint32_t channel, uint32_t a, uint32_t b) {
    uint32_t w = atomic_load_explicit(&g_write, memory_order_relaxed);
    uint32_t r = atomic_load_explicit(&g_read, memory_order_acquire);
    if (w - r >= RING) {
        atomic_fetch_add_explicit(&g_dropped, 1, memory_order_relaxed);
        return;
    }
    Ev *e = &g_ring[w & (RING - 1)];
    e->host = host;
    e->msg = kind | (channel & 0xf) << 4 | (a & 0xff) << 8 | (b & 0xffff) << 16;
    atomic_store_explicit(&g_write, w + 1, memory_order_release);
}

// Words in a Universal MIDI Packet, by its message type (the top four bits).
static const uint8_t UMP_WORDS[16] = {1, 1, 1, 2, 2, 4, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4};

// Decodes Universal MIDI Packets. We ask CoreMIDI for the MIDI 1.0 protocol, so notes
// arrive as type 2 (one word: status, two data bytes) whatever the device speaks, already
// split into whole messages: running status and interleaved real-time bytes are CoreMIDI's
// problem, not ours. Everything else (clock, sysex, MIDI 2.0 voice messages) is skipped.
static void receive_words(uint64_t host, const uint32_t *words, uint32_t count) {
    uint32_t i = 0;
    while (i < count) {
        uint32_t w = words[i];
        uint32_t type = w >> 28;
        i += UMP_WORDS[type];
        if (type != 2) continue;
        uint32_t status = (w >> 16) & 0xf0, channel = (w >> 16) & 0x0f;
        uint32_t a = (w >> 8) & 0x7f, b = w & 0x7f;
        switch (status) {
        case 0x80: push(host, EV_NOTE_OFF, channel, a, b); break;
        // A note-on with no velocity is how many keyboards say note-off.
        case 0x90: push(host, b ? EV_NOTE_ON : EV_NOTE_OFF, channel, a, b); break;
        case 0xb0: push(host, EV_CONTROL, channel, a, b); break;
        case 0xe0: push(host, EV_BEND, channel, 0, a | b << 7); break;
        default: break;
        }
    }
}

static void receive(const MIDIEventList *list) {
    const MIDIEventPacket *p = &list->packet[0];
    for (uint32_t i = 0; i < list->numPackets; i++) {
        // A zero timestamp means "now".
        receive_words(p->timeStamp ? p->timeStamp : mach_absolute_time(), p->words, p->wordCount);
        p = MIDIEventPacketNext(p);
    }
}

// ---- sources ----------------------------------------------------------------------------

// Connects the port to every source it is not connected to yet and forgets the ones that
// have gone. Runs at start, whenever CoreMIDI says the setup changed, and every two seconds
// in case it did not say.
static void rescan(void) {
    if (!g_port) return;
    pthread_mutex_lock(&g_lock);
    MIDIEndpointRef now[MAX_SOURCES];
    uint32_t n = 0;
    ItemCount total = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < total && n < MAX_SOURCES; i++) {
        MIDIEndpointRef src = MIDIGetSource(i);
        if (!src) continue;
        int known = 0;
        for (uint32_t j = 0; j < g_nconnected; j++) if (g_connected[j] == src) known = 1;
        if (!known && MIDIPortConnectSource(g_port, src, NULL) != noErr) continue;
        now[n++] = src;
    }
    memcpy(g_connected, now, n * sizeof now[0]);
    g_nconnected = n;
    atomic_store(&g_sources, n);
    pthread_mutex_unlock(&g_lock);
}

static void notified(const MIDINotification *m, void *ref) {
    (void)ref;
    if (m->messageID == kMIDIMsgSetupChanged || m->messageID == kMIDIMsgObjectAdded ||
        m->messageID == kMIDIMsgObjectRemoved) rescan();
}

static void timer_fired(CFRunLoopTimerRef t, void *info) { (void)t; (void)info; rescan(); }

static void *run(void *arg) {
    (void)arg;
    pthread_setname_np("stem-midi");
    if (MIDIClientCreate(CFSTR("stem"), notified, NULL, &g_client) != noErr) {
        g_client = 0;
        atomic_store(&g_state, atomic_exchange(&g_abandoned, 0) ? 0 : -2);
        return NULL;
    }
    OSStatus s = MIDIInputPortCreateWithProtocol(g_client, CFSTR("stem in"), kMIDIProtocol_1_0, &g_port,
        ^(const MIDIEventList *list, void *src) { (void)src; receive(list); });
    if (s != noErr) {
        MIDIClientDispose(g_client);
        g_client = 0; g_port = 0;
        atomic_store(&g_state, atomic_exchange(&g_abandoned, 0) ? 0 : -3);
        return NULL;
    }
    rescan();
    if (atomic_load(&g_abandoned)) {    // stem_midi_start gave up waiting for us
        MIDIPortDispose(g_port);
        MIDIClientDispose(g_client);
        g_port = 0; g_client = 0; g_nconnected = 0;
        atomic_store(&g_sources, 0);
        atomic_store(&g_abandoned, 0);
        atomic_store(&g_state, 0);
        return NULL;
    }
    // The timer also keeps the run loop from returning for want of anything to wait on.
    CFRunLoopTimerRef timer = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 2.0, 2.0, 0, 0, timer_fired, NULL);
    CFRunLoopAddTimer(CFRunLoopGetCurrent(), timer, kCFRunLoopCommonModes);
    g_loop = CFRunLoopGetCurrent();
    atomic_store(&g_state, 2);
    CFRunLoopRun();
    CFRunLoopTimerInvalidate(timer);
    CFRelease(timer);
    pthread_mutex_lock(&g_lock);
    MIDIPortDispose(g_port);
    if (g_test_source) MIDIEndpointDispose(g_test_source);
    MIDIClientDispose(g_client);
    g_port = 0; g_client = 0; g_test_source = 0; g_nconnected = 0;
    atomic_store(&g_sources, 0);
    pthread_mutex_unlock(&g_lock);
    return NULL;
}

// ---- called from Blood ------------------------------------------------------------------

// Starts listening to every MIDI source. Returns 0, or negative: -1 no thread, -2 no MIDI
// client (the MIDI server cannot be reached), -3 no input port, -4 the MIDI server did not
// answer within five seconds. Starting twice is fine.
int32_t stem_midi_start(void) {
    int state = atomic_load(&g_state);
    if (state == 2) return 0;
    if (state == 1) return -4;      // an abandoned start is still waiting on the MIDI server
    atomic_store(&g_read, 0); atomic_store(&g_write, 0); atomic_store(&g_dropped, 0);
    atomic_store(&g_state, 1);
    if (pthread_create(&g_thread, NULL, run, NULL) != 0) {
        atomic_store(&g_state, 0);
        return -1;
    }
    for (int i = 0; i < 5000 && atomic_load(&g_state) == 1; i++) usleep(1000);
    state = atomic_load(&g_state);
    if (state == 2) return 0;
    if (state == 1) {
        // Leave the thread to it. When the MIDI server does answer, it cleans up and goes.
        atomic_store(&g_abandoned, 1);
        pthread_detach(g_thread);
        return -4;
    }
    pthread_join(g_thread, NULL);
    atomic_store(&g_state, 0);
    return state;
}

void stem_midi_stop(void) {
    if (atomic_load(&g_state) != 2) return;
    CFRunLoopStop(g_loop);
    pthread_join(g_thread, NULL);
    atomic_store(&g_state, 0);
}

static uint64_t host_to_us(uint64_t ticks) {
    static mach_timebase_info_data_t tb;
    if (tb.denom == 0) mach_timebase_info(&tb);
    return ticks / 1000 * tb.numer / tb.denom;
}

// Takes the oldest waiting event, or returns 0 if there is none. Otherwise:
//   bits 0-3   what: 1 note off, 2 note on, 3 control change, 4 pitch bend
//   bits 4-7   channel, 0-15
//   bits 8-15  note number, or controller number
//   bits 16-31 velocity or controller value (0-127), or the bend (0-16383, 8192 is centre)
//   bits 32-63 how long ago it happened, in microseconds (at most about 71 minutes)
uint64_t stem_midi_poll(void) {
    uint32_t r = atomic_load_explicit(&g_read, memory_order_relaxed);
    uint32_t w = atomic_load_explicit(&g_write, memory_order_acquire);
    if (r == w) return 0;
    Ev e = g_ring[r & (RING - 1)];
    atomic_store_explicit(&g_read, r + 1, memory_order_release);
    uint64_t now = mach_absolute_time();
    uint64_t age = e.host < now ? host_to_us(now - e.host) : 0;
    if (age > 0xffffffffull) age = 0xffffffffull;
    return (uint64_t)e.msg | age << 32;
}

// Sources the port is connected to.
uint32_t stem_midi_sources(void) { return atomic_load(&g_sources); }

// Events lost because the ring was full (nobody was polling).
uint64_t stem_midi_dropped(void) { return atomic_load(&g_dropped); }

// Writes the display name of connected source `index` as UTF-8 and returns its length in
// bytes, or 0 if there is no such source.
uint64_t stem_midi_source_name(uint32_t index, uint8_t *out, size_t cap) {
    uint64_t len = 0;
    pthread_mutex_lock(&g_lock);
    if (index < g_nconnected && cap > 0) {
        CFStringRef name = NULL;
        if (MIDIObjectGetStringProperty(g_connected[index], kMIDIPropertyDisplayName, &name) == noErr && name) {
            CFIndex used = 0;
            CFStringGetBytes(name, CFRangeMake(0, CFStringGetLength(name)), kCFStringEncodingUTF8, '?', false,
                             out, (CFIndex)cap, &used);
            len = (uint64_t)used;
            CFRelease(name);
        }
    }
    pthread_mutex_unlock(&g_lock);
    return len;
}

void stem_midi_sleep_us(uint32_t us) { usleep(us); }

// ---- for tests --------------------------------------------------------------------------

// Pushes Universal MIDI Packet words through the decoder as if CoreMIDI had delivered them
// just now. Needs no MIDI server. Not for use while a real source is playing: the ring has
// one producer.
void stem_midi_test_feed(const uint32_t *words, size_t count) {
    receive_words(mach_absolute_time(), words, (uint32_t)count);
}

// Creates a virtual MIDI source named "stem test" in this process and connects to it, so a
// test can send through the real MIDI server with no hardware. Returns 0, or negative.
int32_t stem_midi_test_source(void) {
    if (atomic_load(&g_state) != 2) return -1;
    if (g_test_source) return 0;
    if (MIDISourceCreateWithProtocol(g_client, CFSTR("stem test"), kMIDIProtocol_1_0, &g_test_source) != noErr) {
        g_test_source = 0;
        return -2;
    }
    rescan();
    return 0;
}

// Sends one three-byte MIDI 1.0 message from the virtual source.
int32_t stem_midi_test_send(uint32_t status, uint32_t a, uint32_t b) {
    if (!g_test_source) return -1;
    MIDIEventList list;
    MIDIEventPacket *p = MIDIEventListInit(&list, kMIDIProtocol_1_0);
    uint32_t word = 0x20000000u | (status & 0xff) << 16 | (a & 0x7f) << 8 | (b & 0x7f);
    p = MIDIEventListAdd(&list, sizeof list, p, 0, 1, &word);
    if (!p) return -2;
    return MIDIReceivedEventList(g_test_source, &list) == noErr ? 0 : -3;
}
