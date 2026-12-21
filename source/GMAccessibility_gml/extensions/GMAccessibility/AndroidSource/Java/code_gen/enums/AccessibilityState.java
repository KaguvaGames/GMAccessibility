// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityState
{
    Unknown((int)-1),
    Off((int)0),
    On((int)1);

    private final int value;
    private AccessibilityState(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityState from(int v)
    {
        switch (v)
        {
            case -1:
                return AccessibilityState.Unknown;
            case 0:
                return AccessibilityState.Off;
            case 1:
                return AccessibilityState.On;
            default:
                return null;
        }
    }
}