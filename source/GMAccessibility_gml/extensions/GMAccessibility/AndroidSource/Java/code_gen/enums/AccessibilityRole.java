// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName}.enums;

public enum AccessibilityRole
{
    Text((int)0),
    Heading((int)1),
    Button((int)2),
    CheckBox((int)3),
    RadioButton((int)4),
    Slider((int)5),
    ProgressBar((int)6),
    Image((int)7),
    MenuItem((int)8),
    Tab((int)9);

    private final int value;
    private AccessibilityRole(int v)
    {
        this.value = v;
    }
    public int value()
    {
        return this.value;
    }
    public static AccessibilityRole from(int v)
    {
        switch (v)
        {
            case 0:
                return AccessibilityRole.Text;
            case 1:
                return AccessibilityRole.Heading;
            case 2:
                return AccessibilityRole.Button;
            case 3:
                return AccessibilityRole.CheckBox;
            case 4:
                return AccessibilityRole.RadioButton;
            case 5:
                return AccessibilityRole.Slider;
            case 6:
                return AccessibilityRole.ProgressBar;
            case 7:
                return AccessibilityRole.Image;
            case 8:
                return AccessibilityRole.MenuItem;
            case 9:
                return AccessibilityRole.Tab;
            default:
                return null;
        }
    }
}