// The iOS side of `stem.audiodev.Device`: the same `stem_audio_*` functions as
// audiodev/coreaudio.c, over a RemoteIO unit and an AVAudioSession instead of the macOS
// default-output unit. The render callback only reads from a single-producer
// single-consumer ring of interleaved float frames.
#import <AVFAudio/AVFAudio.h>
#import <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static AudioUnit g_unit;
static float *g_ring;
static uint32_t g_cap;      // samples, power of two
static uint32_t g_channels;
static _Atomic uint32_t g_read, g_write;
static _Atomic uint64_t g_underruns;
static _Atomic uint64_t g_played;   // frames delivered to the device

static OSStatus render(void *ref, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *ts,
                       UInt32 bus, UInt32 frames, AudioBufferList *io) {
    (void)ref; (void)flags; (void)ts; (void)bus;
    float *out = (float *)io->mBuffers[0].mData;
    uint32_t want = frames * g_channels;
    uint32_t r = atomic_load_explicit(&g_read, memory_order_relaxed);
    uint32_t w = atomic_load_explicit(&g_write, memory_order_acquire);
    uint32_t have = w - r;
    uint32_t n = have < want ? have : want;
    for (uint32_t i = 0; i < n; i++) out[i] = g_ring[(r + i) & (g_cap - 1)];
    if (n < want) {
        memset(out + n, 0, (want - n) * sizeof(float));
        atomic_fetch_add_explicit(&g_underruns, 1, memory_order_relaxed);
    }
    atomic_store_explicit(&g_read, r + n, memory_order_release);
    atomic_fetch_add_explicit(&g_played, frames, memory_order_relaxed);
    return noErr;
}

int32_t stem_audio_start(uint32_t sample_rate, uint32_t channels, uint32_t ring_frames) {
    if (g_unit) return -1;
    uint32_t cap = 1;
    while (cap < ring_frames * channels) cap <<= 1;
    g_ring = calloc(cap, sizeof(float));
    if (!g_ring) return -2;
    g_cap = cap; g_channels = channels;
    atomic_store(&g_read, 0); atomic_store(&g_write, 0);
    atomic_store(&g_underruns, 0); atomic_store(&g_played, 0);

    // Playback keeps sounding with the ring switch on silent, which is what an instrument wants.
    AVAudioSession *session = AVAudioSession.sharedInstance;
    NSError *error = nil;
    if (![session setCategory:AVAudioSessionCategoryPlayback error:&error]) NSLog(@"stem audio: category: %@", error);
    [session setPreferredSampleRate:sample_rate error:nil];
    [session setPreferredIOBufferDuration:0.005 error:nil];
    if (![session setActive:YES error:&error]) NSLog(@"stem audio: activate: %@", error);

    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_RemoteIO,
                                   kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(NULL, &d);
    if (!c || AudioComponentInstanceNew(c, &g_unit) != noErr) return -3;
    // The unit converts from this format to whatever rate the hardware settled on.
    AudioStreamBasicDescription f = {0};
    f.mSampleRate = sample_rate;
    f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    f.mChannelsPerFrame = channels;
    f.mBitsPerChannel = 32;
    f.mBytesPerFrame = 4 * channels;
    f.mFramesPerPacket = 1;
    f.mBytesPerPacket = f.mBytesPerFrame;
    AURenderCallbackStruct cb = {render, NULL};
    if (AudioUnitSetProperty(g_unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f) != noErr) return -4;
    if (AudioUnitSetProperty(g_unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb) != noErr) return -5;
    if (AudioUnitInitialize(g_unit) != noErr) return -6;
    if (AudioOutputUnitStart(g_unit) != noErr) return -7;
    return 0;
}

// Frames of free space in the ring.
uint64_t stem_audio_space(void) {
    if (!g_ring) return 0;
    uint32_t used = atomic_load(&g_write) - atomic_load(&g_read);
    return (g_cap - used) / g_channels;
}

// Copies as many whole frames as fit; returns samples written.
uint64_t stem_audio_write(const float *samples, size_t n) {
    if (!g_ring) return 0;
    uint32_t w = atomic_load_explicit(&g_write, memory_order_relaxed);
    uint32_t r = atomic_load_explicit(&g_read, memory_order_acquire);
    uint32_t space = g_cap - (w - r);
    uint32_t m = n < space ? (uint32_t)n : space;
    m -= m % g_channels;
    for (uint32_t i = 0; i < m; i++) g_ring[(w + i) & (g_cap - 1)] = samples[i];
    atomic_store_explicit(&g_write, w + m, memory_order_release);
    return m;
}

uint64_t stem_audio_underruns(void) { return atomic_load(&g_underruns); }
uint64_t stem_audio_played(void) { return atomic_load(&g_played); }
void stem_audio_sleep_us(uint32_t us) { usleep(us); }

void stem_audio_stop(void) {
    if (!g_unit) return;
    AudioOutputUnitStop(g_unit);
    AudioUnitUninitialize(g_unit);
    AudioComponentInstanceDispose(g_unit);
    g_unit = NULL;
    free(g_ring); g_ring = NULL;
    [AVAudioSession.sharedInstance setActive:NO error:nil];
}
