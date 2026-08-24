/*
 * Gatekeeper — modgui behaviour: one caption swap.
 *
 * Both switches are bound declaratively in icon-gatekeeper.html
 * (mod-widget="switch" + mod-role="input-control-port"), so MOD-UI does the
 * toggling, the on/off classes, and the syncing from preset recall and
 * hardware addressing. All that's left is the big button's caption: with
 * INVERT engaged, pressing it mutes rather than opens, and a button labelled
 * OPEN that mutes is a trap on a dark stage.
 *
 * The `start` event carries the current value of every port, so the caption is
 * right on load too — not just after the next change.
 */

function (event, funcs) {

    function setCaption(icon, invert) {
        icon.find('.gatekeeper-switch-title').text(invert > 0.5 ? 'MUTE' : 'OPEN');
    }

    if (event.type === 'start') {
        event.ports.forEach(function (port) {
            if (port.symbol === 'invert') {
                setCaption(event.icon, port.value);
            }
        });
        return;
    }

    if (event.type === 'change' && event.symbol === 'invert') {
        setCaption(event.icon, event.value);
    }
}
