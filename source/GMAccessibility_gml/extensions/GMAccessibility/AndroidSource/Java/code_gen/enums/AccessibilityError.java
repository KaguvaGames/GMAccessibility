// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityError
{
    Ok((int)0),
    Unsupported((int)-1),
    InvalidArgument((int)-2),
    NoScreenReader((int)-3),
    NotFound((int)-4),
    NoVoice((int)-5),
    Failed((int)-6);

    private final int value;
    private AccessibilityError(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityError from(int v)
    {
        switch (v)
        {
            case 0:
                return AccessibilityError.Ok;
            case -1:
                return AccessibilityError.Unsupported;
            case -2:
                return AccessibilityError.InvalidArgument;
            case -3:
                return AccessibilityError.NoScreenReader;
            case -4:
                return AccessibilityError.NotFound;
            case -5:
                return AccessibilityError.NoVoice;
            case -6:
                return AccessibilityError.Failed;
            default:
                return null;
        }
    }
}