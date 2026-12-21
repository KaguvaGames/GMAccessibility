"""Prints the demo's elements as AT-SPI (what Orca reads) gives them, then presses some, as a screen reader does."""
import gi
gi.require_version('Atspi', '2.0')
from gi.repository import Atspi

S = Atspi.StateType


def show(o):
    states = [n.lower() for n in ('ACTIVE', 'FOCUSED', 'CHECKED', 'SELECTED') if o.get_state_set().contains(getattr(S, n))]
    if not o.get_state_set().contains(S.SENSITIVE):
        states.append('disabled')
    line = f"{o.get_role_name()} '{o.get_name()}'" + (f" ({o.get_description()})" if o.get_description() else '')
    if o.get_component_iface():
        e = o.get_extents(Atspi.CoordType.SCREEN)
        line += f' at {e.x},{e.y} {e.width}x{e.height}'
    v = o.get_value_iface()
    if v:
        line += f" value {v.get_current_value()} of {v.get_minimum_value()} to {v.get_maximum_value()} '{v.get_text()}'"
    return line + ' ' + ' '.join(states)


desktop = Atspi.get_desktop(0)
game = next((a for a in (desktop.get_child_at_index(i) for i in range(desktop.get_child_count())) if a and a.get_toolkit_name() == 'GameMaker'), None)
print('programs:', [a.get_name() for a in (desktop.get_child_at_index(i) for i in range(desktop.get_child_count())) if a])
if game:
    print(show(game))
    window = game.get_child_at_index(0)
    print('  ' + show(window))
    items = [window.get_child_at_index(i) for i in range(window.get_child_count())]
    for o in items:
        print('    ' + show(o))
    for o in items:
        a, n = o.get_action_iface(), o.get_name()
        if n in ('Play', 'Play online', 'Music', 'Volume') and a:
            print('press', n, a.get_action_name(0), a.do_action(0))
        if n == 'Hard':
            print('focus', n, o.get_component_iface().grab_focus())
    e = items[5].get_extents(Atspi.CoordType.SCREEN)
    hit = window.get_component_iface().get_accessible_at_point(e.x + 5, e.y + 5, Atspi.CoordType.SCREEN)
    print('at its place:', hit.get_name() if hit else None, '=', items[5].get_name())
