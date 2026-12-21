// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.codecs;

import java.nio.ByteBuffer;

import ${YYAndroidPackageName}.GMExtWire;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import ${YYAndroidPackageName}.records.*;

public final class AccessibilityVoiceCodec {
    private AccessibilityVoiceCodec()
    {
    }
    public static AccessibilityVoice read(ByteBuffer b)
    {
        String id = GMExtWire.readString(b);

        String name = GMExtWire.readString(b);

        String language = GMExtWire.readString(b);

        boolean is_default = GMExtWire.readBool(b);

        boolean online = GMExtWire.readBool(b);

        return new AccessibilityVoice(id, name, language, is_default, online);
    }

    public static void write(GMExtWire.IByteWriter b, AccessibilityVoice obj)
    {
        GMExtWire.writeString(b, obj.id());

        GMExtWire.writeString(b, obj.name());

        GMExtWire.writeString(b, obj.language());

        GMExtWire.writeBool(b, obj.is_default());

        GMExtWire.writeBool(b, obj.online());

    }
}