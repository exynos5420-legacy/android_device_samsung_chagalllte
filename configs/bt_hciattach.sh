#!/system/bin/sh
# BCM4354 (BlueZ): load the patchram and attach the H4 line discipline,
# with the device's Bluetooth address from efs (copied by init).
ADDR=$(cat /data/misc/bluetoothd/bt_addr 2>/dev/null)
BDADDR=
if [ -n "$ADDR" ]; then
    BDADDR="--bd_addr $ADDR"
fi
exec /system/bin/brcm_patchram_plus $BDADDR --enable_hci --enable_lpm \
    --no2bytes --tosleep=50000 --baudrate 3000000 --use_baudrate_for_download \
    --patchram /system/vendor/firmware/BT_FW_VER_BCM4354_003.001.012.0184.0286_Chagall_WIFI_ORC.hcd \
    /dev/ttySAC0
