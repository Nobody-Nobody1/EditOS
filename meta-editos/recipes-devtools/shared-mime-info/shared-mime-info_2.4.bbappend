# Skip file-rdeps QA for shared-mime-info
INSANE_SKIP:shared-mime-info += "file-rdeps"

python () {
    bb.warn(">>> meta-editos bbappend for shared-mime-info IS ACTIVE <<<")
}