# hardware/lenovo

Lenovo device support code that does not belong in a device tree.

## Soong modules

| Module | Install path | Description |
| ------ | ------------ | ----------- |
| `android.hardware.lenovo.bluetooth.audio-impl` | `/vendor/lib64/android.hardware.bluetooth.audio-impl.so` | Bluetooth audio provider, built against `android.hardware.bluetooth.audio-V5`. Declares the `IBluetoothAudioProviderFactory/default` instance in its VINTF fragment. |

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
```

## Why the module name is not the AOSP one

The audio HAL on the affected device is a prebuilt, and it carries the AOSP
example service implementation (`libaudioserviceexampleimpl.so`), which binds
the provider in its `ModuleBluetooth` constructor:

```
libaudiocorehal.{default,qti}.so
  -> libaudioserviceexampleimpl.so
       -> android.hardware.bluetooth.audio-impl.so   (this module)
```

That consumer resolves the provider through an undefined reference to
`createIBluetoothAudioProviderFactory()`, so the output file and its SONAME must
be exactly the AOSP ones. The module name cannot be: AOSP declares the same name
in `hardware/interfaces/bluetooth/audio/aidl/default`, and `prefer` only
arbitrates prebuilts against source modules, not two source modules. The module
name is therefore namespaced and `stem` pins the output file; the SONAME follows
the stem.

The AOSP module of the same name is left untouched. It is only ever built if a
product lists it in `PRODUCT_PACKAGES`, which this one does not. No platform
repository is modified by using this module.

## AIDL version

The provider is built against the latest frozen version
(`android.hardware.bluetooth.audio-V5`) and the VINTF fragment declares version
5 to match.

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
| `AudioConfiguration` | 112 | 112 | same |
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
