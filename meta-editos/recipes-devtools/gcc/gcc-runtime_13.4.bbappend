# Disable file-rdeps QA check for libstdc++
INSANE_SKIP:libstdc++ += "file-rdeps"

python () {
    bb.warn(">>> meta-editos bbappend for gcc-runtime IS ACTIVE <<<")
}