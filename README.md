# hardware/lenovo

Lenovo device support code that does not belong in a device tree.

## Soong modules

| Module | Install path | Description |
| ------ | ------------ | ----------- |
| `android.hardware.lenovo.bluetooth.audio-impl` | `/vendor/lib64/android.hardware.lenovo.bluetooth.audio-impl.so` | Bluetooth audio provider, built against `android.hardware.bluetooth.audio-V5`. Declares the `IBluetoothAudioProviderFactory/default` instance in its VINTF fragment. |
| `libbluetooth_audio_session_aidl_lenovo` | `/vendor/lib64/libbluetooth_audio_session_aidl_lenovo.so` | The Android 16 AIDL session library, built against `android.hardware.bluetooth.audio-V5`, plus the `BluetoothAudioSession::IsSessionReady()` overload that prebuilts built against `android.hardware.bluetooth.audio-V4` still call. |

## Soong options

| Namespace | Variable | Description | Default |
| --------- | -------- | ----------- | ------- |
| LENOVO_BLUETOOTH_AUDIO | enabled | Build and install the Bluetooth audio provider | false |

## Enabling a module from a device tree

```
PRODUCT_SOONG_NAMESPACES += hardware/lenovo

SOONG_CONFIG_NAMESPACES += LENOVO_BLUETOOTH_AUDIO
SOONG_CONFIG_LENOVO_BLUETOOTH_AUDIO := enabled
SOONG_CONFIG_LENOVO_BLUETOOTH_AUDIO_enabled := true

PRODUCT_PACKAGES += android.hardware.lenovo.bluetooth.audio-impl
PRODUCT_PACKAGES += libbluetooth_audio_session_aidl_lenovo
```

## Why the module keeps a name of its own

The audio HAL on the affected device is a prebuilt, and it carries the AOSP
example service implementation (`libaudioserviceexampleimpl.so`), which binds
the provider in its `ModuleBluetooth` constructor:

```
libaudiocorehal.{default,qti}.so
  -> libaudioserviceexampleimpl.so
       -> createIBluetoothAudioProviderFactory()   (this module)
```

Building the provider under the AOSP name is not possible. AOSP declares a
module of that name in `hardware/interfaces/bluetooth/audio/aidl/default`, and
two modules producing the same output file is a hard error in the ninja graph,
whether or not the AOSP one is installed:

```
multiple rules generate out/target/product/<device>/symbols/vendor/lib64/android.hardware.bluetooth.audio-impl.so
```

`prefer` cannot arbitrate, because it only chooses between a prebuilt and a
source module. Giving this module a name of its own is also why no platform
repository has to be modified: the AOSP module is simply never installed.

The one thing that then has to follow is the consumer: the prebuilt carries a
`DT_NEEDED` for the name Qualcomm's blob used, and the device tree retargets it
to this module's SONAME in `extract-files.py`.

## Session library

`libaudioserviceexampleimpl.so` also calls into the AIDL session library, and it
was built against `android.hardware.bluetooth.audio-V4`. It passes AIDL types
by value (`GetAudioConfig()` returns an `AudioConfiguration`), so the session
library it shares with the provider must use a matching layout. The platform
library is built against V6, where those types grew (see below), so
`libbluetooth_audio_session_aidl_lenovo` is the Android 16 session library built
against V5. The device tree points the prebuilt at it instead of the platform
library in `extract-files.py`.

Two parts of the Android 16 library are left out: the LE Audio software
offload path, whose libraries are only visible to `hardware/interfaces` and
which the device never enables (`persist.vendor.audio.leaudio_sw_offload`), and
the HIDL middleware, which nothing in this process calls.

The prebuilt also calls an overload that no longer exists:

```
libaudioserviceexampleimpl.so
  -> BluetoothAudioSession::IsSessionReady()   (was libbluetooth_audio_session_aidl.so)
```

That overload with no argument no longer exists. It was split into a public
`IsSessionReady(bool is_primary_hal)` and a private `IsSessionReadyInternal()`,
used by the library itself. The two differ in one respect: `IsSessionReady()`
applies an LE Audio software offload adjustment, and only when
`is_primary_hal` is false.

`IsSessionReady(true)` therefore skips that adjustment and computes the plain
readiness check, which is what the removed overload did. This is not only what
the source says but what the prebuilt itself did: its `IsSessionReady()` neither
reads `persist.vendor.audio.leaudio_sw_offload` nor references the flag.

## AIDL version

The provider and the session library are built against
`android.hardware.bluetooth.audio-V5`, and the VINTF fragment declares version 5
to match.

Measured difference between the generated V4 and V5 headers: 8 of 195 files
differ. `IBluetoothAudioPort.h` and `IBluetoothAudioProviderFactory.h` differ
only in the version constant and the interface hash. Every structural change is
in an LE Audio type:

| Header | Change |
| ------ | ------ |
| `LeAudioCodecConfiguration.h` | `opusConfig` added to the union |
| `UnicastCapability.h` | `opusCapabilities` added to the union, `audioLocation` field added |
| `BroadcastCapability.h` | `audioLocation` field added |
| `CodecSpecificConfigurationLtv.h` | `US20000`, `MONO` enum values added |
| `CodecSpecificCapabilitiesLtv.h` | `US20000`, `US20000PREFERRED` enum values added |

Measured layout of the types that cross the provider boundary, V4 versus V5:

| Type | V4 | V5 | |
| ---- | -- | -- | - |
| `AudioConfiguration` | 120 | 120 | same |
| `PresentationPosition` | 32 | 32 | same |
| `AudioContext` | 4 | 4 | same |
| `CodecCapabilities` | 168 | 168 | same |
| `CodecConfiguration` | 88 | 88 | same |
| `LeAudioConfiguration` | 104 | 104 | same |
| `LeAudioCodecConfiguration` | 32 | 32 | same |
| `SinkMetadata` | 24 | 24 | same |
| `SourceMetadata` | 24 | 24 | same |
| `PlaybackTrackMetadata` | 136 | 136 | same |
| `RecordTrackMetadata` | 128 | 128 | same |
| `AudioCapabilities` | 400 | 424 | differs |
| `LeAudioCodecCapabilitiesSetting` | 392 | 416 | differs |
| `UnicastCapability` | 168 | 176 | differs |
| `BroadcastCapability` | 56 | 64 | differs |

Every type whose layout differs is an LE Audio capability payload. The types
carried by the A2DP and HFP paths are identical between the two versions.

The platform session library on Android 17 is built against V6, where
`AudioConfiguration` is 128 bytes and `LeAudioConfiguration` 112 (104 in V4 and
V5), which is why the session library is built here.
