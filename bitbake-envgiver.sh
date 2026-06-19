# This script must be sourced, not executed:
#   source bitbake-envgiver.sh

ORIG_DIR="$(pwd)"

POKY="$HOME/poky"

cd "$POKY" || return 1
source oe-init-build-env >/dev/null

cd "$ORIG_DIR" || return 1

echo "Yocto environment loaded. Returned to: $ORIG_DIR"