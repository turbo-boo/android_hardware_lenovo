//
// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
//

#pragma once

namespace aidl::android::hardware::bluetooth::audio {

// Only the members this shim needs to name are declared here; the class layout
// belongs to libbluetooth_audio_session_aidl, which owns every instance this is
// called on.
class BluetoothAudioSession {
  public:
    bool IsSessionReady();
    bool IsSessionReady(bool is_primary_hal);
};

}  // namespace aidl::android::hardware::bluetooth::audio
