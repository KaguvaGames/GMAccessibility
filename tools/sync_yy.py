"""Run after every extgen run (tools/mac/extgen.sh does): what GMAccessibility.yy needs and extgen does not write.
The proxy files, Android's <queries> for the speech service, and the iOS frameworks."""
import json, pathlib, re

p = pathlib.Path(__file__).resolve().parents[1] / 'source/GMAccessibility_gml/extensions/GMAccessibility/GMAccessibility.yy'
d = json.loads(re.sub(r',(\s*[}\]])', r'\1', p.read_text(encoding='utf-8')))
f = d['files'][0]
# TargetMask is the bit's number: 5 HTML5, 6 Windows, 1 macOS, 7 Linux
f['ProxyFiles'] = [{"$GMProxyFile": "", "%Name": n, "name": n, "resourceType": "GMProxyFile", "resourceVersion": "2.0", "TargetMask": m}
                   for n, m in (('GMAccessibility.js', 5), ('GMAccessibility.dll', 6), ('libGMAccessibility.dylib', 1), ('libGMAccessibility.so', 7))]
f['final'] = 'accessibility_shutdown'
d['extensionVersion'] = '1.0.0'
d['description'] = 'Screen readers, accessibility settings, system voices, readable menus'
# Android 11 and newer hide the speech service from a game that does not ask for it
d['androidcodeinjection'] = ('\r\n<YYAndroidManifestManifestInject>\r\n<queries><intent><action android:name="android.intent.action.TTS_SERVICE" /></intent></queries>\r\n'
                             '</YYAndroidManifestManifestInject>\r\n')
d['iosSystemFrameworkEntries'] = [{"$GMExtensionFrameworkEntry": "", "%Name": n, "embed": 0, "name": n, "resourceType": "GMExtensionFrameworkEntry",
                                   "resourceVersion": "2.0", "weakReference": False} for n in ('AVFoundation.framework', 'MediaAccessibility.framework')]
p.write_text(json.dumps(d, indent=2, ensure_ascii=False) + '\n', encoding='utf-8', newline='\n')
print('GMAccessibility.yy:', len(f['functions']), 'functions')
