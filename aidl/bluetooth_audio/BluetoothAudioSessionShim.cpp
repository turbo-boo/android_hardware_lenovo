//
// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
//

#include "BluetoothAudioSessionShim.h"

namespace aidl::android::hardware::bluetooth::audio {

// Libraries built against android.hardware.bluetooth.audio-V4 or earlier call
// BluetoothAudioSession::IsSessionReady() with no argument. That overload no
// longer exists: it was split into
//
//   IsSessionReady(bool is_primary_hal)   public
//   IsSessionReadyInternal()              private, used by the library itself
//
// which differ in exactly one respect. IsSessionReady() applies an LE Audio
// software offload adjustment, and only when is_primary_hal is false:
//
//   if (leaudio_sw_offload && persist.vendor.audio.leaudio_sw_offload)
//     if (!is_primary_hal) is_mq_valid &= is_using_swoffload_;
//
// IsSessionReady(true) therefore skips that adjustment and computes the plain
// readiness check, which is what the removed overload did - confirmed against
// the prebuilt this shim replaces, whose IsSessionReady() neither reads the
// property nor references the flag.
bool BluetoothAudioSession::IsSessionReady() {
    return IsSessionReady(/*is_primary_hal=*/true);
}

}  // namespace aidl::android::hardware::bluetooth::audio
