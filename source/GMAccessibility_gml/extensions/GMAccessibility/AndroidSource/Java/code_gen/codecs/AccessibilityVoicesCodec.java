// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.codecs;

import java.nio.ByteBuffer;

import ${YYAndroidPackageName}.GMExtWire;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import java.util.List;
import ${YYAndroidPackageName}.records.*;

public final class AccessibilityVoicesCodec {
    private AccessibilityVoicesCodec()
    {
    }
    public static AccessibilityVoices read(ByteBuffer b)
    {
        boolean success = GMExtWire.readBool(b);

        java.util.List<AccessibilityVoice> voices = GMExtWire.readList(b, bb -> AccessibilityVoiceCodec.read(bb));

        return new AccessibilityVoices(success, voices);
    }

    public static void write(GMExtWire.IByteWriter b, AccessibilityVoices obj)
    {
        GMExtWire.writeBool(b, obj.success());

        GMExtWire.writeList(b, obj.voices(), (bb, x) -> AccessibilityVoiceCodec.write(bb, x));

    }
}