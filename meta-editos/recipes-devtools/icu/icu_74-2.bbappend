# Skip file-rdeps QA for all ICU subpackages that depend on libgcc_s
INSANE_SKIP:libicutu   += "file-rdeps"
INSANE_SKIP:libicuuc   += "file-rdeps"
INSANE_SKIP:libicui18n += "file-rdeps"
INSANE_SKIP:libicuio   += "file-rdeps"
INSANE_SKIP:icu        += "file-rdeps"

python () {
    bb.warn(">>> meta-editos bbappend for icu IS ACTIVE <<<")
}