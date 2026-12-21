// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityAction
{
    Focus((int)0),
    Activate((int)1),
    Increment((int)2),
    Decrement((int)3);

    private final int value;
    private AccessibilityAction(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityAction from(int v)
    {
        switch (v)
        {
            case 0:
                return AccessibilityAction.Focus;
            case 1:
                return AccessibilityAction.Activate;
            case 2:
                return AccessibilityAction.Increment;
            case 3:
                return AccessibilityAction.Decrement;
            default:
                return null;
        }
    }
}