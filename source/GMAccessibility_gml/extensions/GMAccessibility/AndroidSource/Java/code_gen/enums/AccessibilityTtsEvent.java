// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityTtsEvent
{
    Started((int)0),
    Word((int)1),
    Finished((int)2),
    Stopped((int)3),
    Failed((int)4);

    private final int value;
    private AccessibilityTtsEvent(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityTtsEvent from(int v)
    {
        switch (v)
        {
            case 0:
                return AccessibilityTtsEvent.Started;
            case 1:
                return AccessibilityTtsEvent.Word;
            case 2:
                return AccessibilityTtsEvent.Finished;
            case 3:
                return AccessibilityTtsEvent.Stopped;
            case 4:
                return AccessibilityTtsEvent.Failed;
            default:
                return null;
        }
    }
}