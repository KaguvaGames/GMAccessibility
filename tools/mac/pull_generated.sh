#!/bin/bash
# Copies what extgen generated on the Mac (and the Mac/iOS binaries) back into this repo.
# Run it after every extgen run, before the next sync_to_mac.sh / sync_to_windowspc.sh: those send this repo's
# GMAccessibility.yy, which must be the one extgen patched.
set -e
cd "$(dirname "$0")/../../.."
E=GMAccessibility/source/GMAccessibility_gml/extensions/GMAccessibility
ssh macmini "cd ~/Github && tar cf - GMAccessibility/docs GMAccessibility/source/GMAccessibility_gml/scripts/GMAccessibility_API GMAccessibility/source/GMAccessibility_gml/scripts/ExtensionCore_api \
  $E/GMAccessibility.yy $E/injections $E/AndroidSource/Java $E/source/code_gen $E/source/cmake $E/source/CMakeLists.txt \
  $E/source/CMakePresets.json $E/source/extgen.schema.json $E/source/src/native/GMAccessibility_native.h \
  \$(ls -d $E/libGMAccessibility.dylib $E/iOSSourceFromMac 2>/dev/null)" | tar xf -
