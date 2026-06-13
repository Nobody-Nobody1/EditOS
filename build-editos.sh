#!/bin/bash

# Load Yocto environment
cd ~/poky
source oe-init-build-env >/dev/null

# Build your custom image
bitbake editos-image