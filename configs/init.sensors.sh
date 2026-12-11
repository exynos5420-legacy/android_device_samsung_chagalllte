#!/system/bin/sh
# The sensor drivers add enable/poll_delay after the input device's uevent,
# so ueventd cannot set them; let the sensors HAL (system_server) use them.
for d in /sys/class/input/input*; do
    for a in enable poll_delay; do
        if [ -e $d/$a ]; then
            chown system input $d/$a
            chmod 0664 $d/$a
        fi
    done
done
