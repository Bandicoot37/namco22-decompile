# Positional guns

Time Crisis, Time Crisis II and Crisis Zone. HID gamepads, recoil = output report `02 00|01`.
Found automatically: Aliens gun (04B4:6870), Arduino Leonardo / Micro, SparkFun Pro Micro. Others: pick them in **Device**.

Esc menu > **Positional Guns**: choose Gun 1 / Gun 2 / OFF, calibrate, assign trigger / pedal / coin (defaults: buttons 0 / 1 / 2).
If recoil kicks the other gun, set **Recoil device** to "swapped".
With HID recoil ON, remove the `ghd` lines from OutputHooker.

Outputs (MAME network protocol, tcp 127.0.0.1:8000), `P1_` or `P2_` after the chosen gun:
`P1_CtmRecoil`, `P1_Ammo`, `P1_Life`, `P1_Damage`, `Credits`, `GameStatus`.
Addresses from DJ GLiTCH's MAME-LUA-SCRIPT-STATE-OUTPUTS database (GPL-3.0).

Linux only, to allow writing the recoil report, in `/etc/udev/rules.d/70-alien-gun.rules`:

    KERNEL=="hidraw*", ATTRS{idVendor}=="04b4", ATTRS{idProduct}=="6870", MODE="0666"

then `sudo udevadm control --reload && sudo udevadm trigger`.

For an Arduino gun on Linux, add the same rule with its own idVendor / idProduct.
