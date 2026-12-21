// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityPriority
{
    Polite((int)0),
    Assertive((int)1);

    private final int value;
    private AccessibilityPriority(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityPriority from(int v)
    {
        switch (v)
        {
            case 0:
                return AccessibilityPriority.Polite;
            case 1:
                return AccessibilityPriority.Assertive;
            default:
                return null;
        }
    }
}