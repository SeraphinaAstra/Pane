#!/bin/sh
set -e
for s in seatd pane-session; do
	ln -sf /etc/init.d/$s "$1/etc/runlevels/default/$s"
done
rm -f "$1/etc/init.d/S70seatd"
