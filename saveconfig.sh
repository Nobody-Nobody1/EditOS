#!/bin/bash

# Read destination from external config file
DEST=$(cat saveconfig_path.txt)

CONFIG_FILE="/home/bibha/linux-6.6.7/.config"

mkdir -p "$DEST"
cp "$CONFIG_FILE" "$DEST/kernel-config-$(date +%Y%m%d-%H%M%S).txt"

echo "Saved kernel config to $DEST"