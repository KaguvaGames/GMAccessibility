// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.codecs;

import java.nio.ByteBuffer;

import ${YYAndroidPackageName}.GMExtWire;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import ${YYAndroidPackageName}.records.*;

public final class AccessibilitySettingsCodec {
    private AccessibilitySettingsCodec()
    {
    }
    public static AccessibilitySettings read(ByteBuffer b)
    {
        int screen_reader = GMExtWire.readI32(b);

        String reader_name = GMExtWire.readString(b);

        int reduce_motion = GMExtWire.readI32(b);

        int high_contrast = GMExtWire.readI32(b);

        int reduce_transparency = GMExtWire.readI32(b);

        int invert_colors = GMExtWire.readI32(b);

        int color_help = GMExtWire.readI32(b);

        int bold_text = GMExtWire.readI32(b);

        int captions = GMExtWire.readI32(b);

        int mono_audio = GMExtWire.readI32(b);

        int dark_mode = GMExtWire.readI32(b);

        double text_scale = GMExtWire.readF64(b);

        boolean simulated = GMExtWire.readBool(b);

        return new AccessibilitySettings(screen_reader, reader_name, reduce_motion, high_contrast, reduce_transparency, invert_colors, color_help, bold_text, captions, mono_audio, dark_mode, text_scale, simulated);
    }

    public static void write(GMExtWire.IByteWriter b, AccessibilitySettings obj)
    {
        GMExtWire.writeI32(b, obj.screen_reader());

        GMExtWire.writeString(b, obj.reader_name());

        GMExtWire.writeI32(b, obj.reduce_motion());

        GMExtWire.writeI32(b, obj.high_contrast());

        GMExtWire.writeI32(b, obj.reduce_transparency());

        GMExtWire.writeI32(b, obj.invert_colors());

        GMExtWire.writeI32(b, obj.color_help());

        GMExtWire.writeI32(b, obj.bold_text());

        GMExtWire.writeI32(b, obj.captions());

        GMExtWire.writeI32(b, obj.mono_audio());

        GMExtWire.writeI32(b, obj.dark_mode());

        GMExtWire.writeF64(b, obj.text_scale());

        GMExtWire.writeBool(b, obj.simulated());

    }
}