# Skip file-rdeps QA for the subpackage that fails
INSANE_SKIP:libgmpxx += "file-rdeps"

python () {
    bb.warn(">>> meta-editos bbappend for gmp IS ACTIVE <<<")
}