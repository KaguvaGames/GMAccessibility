// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.records;

import ${YYAndroidPackageName}.GMExtWire;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import ${YYAndroidPackageName}.codecs.*;

import java.nio.ByteBuffer;

public record AccessibilitySettings(int screen_reader, String reader_name, int reduce_motion, int high_contrast, int reduce_transparency, int invert_colors, int color_help, int bold_text, int captions, int mono_audio, int dark_mode, double text_scale, boolean simulated) implements GMExtWire.ITypedStruct
{
    public static final int CODEC_ID = 0;
    @Override
    public void encode(GMExtWire.IByteWriter b)
    {
        AccessibilitySettingsCodec.write(b, this);
    }
}
